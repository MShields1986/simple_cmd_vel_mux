#include "simple_cmd_vel_mux.h"
#include "cmd_vel_sub.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>


CmdVelMux::CmdVelMux()
    : rclcpp::Node("simple_cmd_vel_mux"),
      rate_val_(30.0),
      stop_publishing_on_timeout_(false),
      has_active_sub_(false),
      prev_had_active_sub_(false)
{
    RCLCPP_INFO_STREAM(get_logger(), "simple_cmd_vel_mux : Initialising...");

    cmd_vel_topic_              = declare_parameter<std::string>("publisher.topic", "/cmd_vel");
    rate_val_                   = declare_parameter<double>("publisher.rate", 30.0);
    stop_publishing_on_timeout_ = declare_parameter<bool>("publisher.stop_publishing_on_timeout", false);

    if (rate_val_ <= 0.0)
    {
        throw std::runtime_error("publisher.rate must be > 0");
    }

    RCLCPP_INFO_STREAM(get_logger(), "simple_cmd_vel_mux : Output topic: " << cmd_vel_topic_);
    RCLCPP_INFO_STREAM(get_logger(), "simple_cmd_vel_mux : Output rate: " << rate_val_);
    RCLCPP_INFO_STREAM(get_logger(), "simple_cmd_vel_mux : Stop publishing on timeout: "
                                     << (stop_publishing_on_timeout_ ? "true" : "false"));

    cmd_vel_pub_ = create_publisher<geometry_msgs::msg::Twist>(cmd_vel_topic_, 10);

    const auto priorities = declare_parameter<std::vector<int64_t>>(
        "subscribers.priorities", std::vector<int64_t>{});
    const auto topics = declare_parameter<std::vector<std::string>>(
        "subscribers.topics", std::vector<std::string>{});
    const auto timeouts = declare_parameter<std::vector<double>>(
        "subscribers.time_outs", std::vector<double>{});

    if (priorities.empty())
    {
        throw std::runtime_error("subscribers.priorities is empty");
    }
    if (priorities.size() != topics.size() or priorities.size() != timeouts.size())
    {
        throw std::runtime_error(
            "subscribers.priorities, subscribers.topics, subscribers.time_outs must have equal length");
    }

    // Build a permutation that sorts by priority so the startup log
    // (and tick-time traversal) reads in priority order.
    std::vector<std::size_t> order(priorities.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(),
              [&](std::size_t a, std::size_t b) { return priorities[a] < priorities[b]; });

    // Reject duplicates so the user sees a clear error instead of an
    // undefined "which one wins" race at runtime.
    for (std::size_t i = 1; i < order.size(); ++i)
    {
        if (priorities[order[i]] == priorities[order[i - 1]])
        {
            throw std::runtime_error("subscribers.priorities contains duplicates");
        }
    }

    cmd_vel_subs_.reserve(priorities.size());
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        const std::size_t src = order[i];
        if (priorities[src] < 0)
        {
            throw std::runtime_error("subscribers.priorities entries must be non-negative");
        }
        const unsigned int priority_val = static_cast<unsigned int>(priorities[src]);
        const std::string& topic = topics[src];
        const auto timeout = rclcpp::Duration::from_seconds(timeouts[src]);

        cmd_vel_subs_.emplace_back(priority_val, topic, timeout, now());

        const std::size_t idx = cmd_vel_subs_.size() - 1;
        cmd_vel_subs_.back().sub_ = create_subscription<geometry_msgs::msg::Twist>(
            topic, 10,
            [this, idx](const geometry_msgs::msg::Twist::ConstSharedPtr msg)
            {
                callBack(msg, idx);
            });
    }

    RCLCPP_INFO_STREAM(get_logger(), "simple_cmd_vel_mux : Initialised with the following subscriptions:");
    for (const auto& sub : cmd_vel_subs_)
    {
        RCLCPP_INFO_STREAM(get_logger(),
            "simple_cmd_vel_mux : Priority: " << sub.priority_
            << " Topic: " << sub.topic_
            << " Timeout: " << sub.timeout_.seconds() << "s");
    }

    const auto period = std::chrono::duration<double>(1.0 / rate_val_);
    timer_ = create_wall_timer(
        std::chrono::duration_cast<std::chrono::nanoseconds>(period),
        [this]() { tick(); });
}


void CmdVelMux::callBack(const geometry_msgs::msg::Twist::ConstSharedPtr msg, std::size_t index)
{
    RCLCPP_DEBUG_STREAM(get_logger(),
        "simple_cmd_vel_mux : Received message on: " << cmd_vel_subs_[index].topic_);
    cmd_vel_subs_[index].cmd_vel_.linear = msg->linear;
    cmd_vel_subs_[index].cmd_vel_.angular = msg->angular;
    cmd_vel_subs_[index].last_call_ = now();
    cmd_vel_subs_[index].active_ = true;
}


void CmdVelMux::checkPriority()
{
    const CmdVelSub* active_sub = nullptr;
    unsigned int active_priority = std::numeric_limits<unsigned int>::max();
    const auto t_now = now();
    const auto logger = get_logger();

    for (auto& sub : cmd_vel_subs_)
    {
        sub.checkTimeout(t_now, logger);

        if (sub.active_ and sub.priority_ < active_priority)
        {
            active_sub = &sub;
            active_priority = sub.priority_;
        }
    }

    has_active_sub_ = (active_sub != nullptr);
    if (has_active_sub_)
    {
        cmd_vel_ = active_sub->cmd_vel_;
        curr_sub_topic_ = active_sub->topic_;
    }
    else
    {
        cmd_vel_ = geometry_msgs::msg::Twist();
        curr_sub_topic_ = "NULL";
    }

    if (curr_sub_topic_ != prev_sub_topic_)
    {
        RCLCPP_INFO_STREAM(get_logger(), "simple_cmd_vel_mux : Active sub: " << curr_sub_topic_);
        prev_sub_topic_ = curr_sub_topic_;
    }
}


void CmdVelMux::tick()
{
    checkPriority();

    // When stop_publishing_on_timeout_ is set, only publish while a source
    // is active, plus exactly one trailing zero on the active->inactive
    // transition. Otherwise, always publish (zeros when no source active).
    const bool publish_now =
        has_active_sub_
        or not stop_publishing_on_timeout_
        or prev_had_active_sub_;

    if (publish_now)
    {
        cmd_vel_pub_->publish(cmd_vel_);
    }
    prev_had_active_sub_ = has_active_sub_;
}


int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    int rc = 0;
    try
    {
        auto node = std::make_shared<CmdVelMux>();
        rclcpp::spin(node);
    }
    catch (const std::exception& e)
    {
        RCLCPP_ERROR_STREAM(rclcpp::get_logger("simple_cmd_vel_mux"), e.what());
        rc = 1;
    }
    rclcpp::shutdown();
    return rc;
}
