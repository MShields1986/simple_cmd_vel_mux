#include "simple_cmd_vel_mux.h"
#include "cmd_vel_sub.h"

#include <algorithm>
#include <limits>


class CmdVelFunctor
{
private:
    std::size_t index_;
    CmdVelMux* node_;

public:
    CmdVelFunctor(
        std::size_t index,
        CmdVelMux* node
        ) :
        index_(index),
        node_(node)
    {
    }

    void operator()(const geometry_msgs::Twist::ConstPtr& msg)
    {
        node_->callBack(msg, index_);
    }
};


CmdVelMux::CmdVelMux(int argc, char **argv)
    : rate_val_(0),
      stop_publishing_on_timeout_(false),
      has_active_sub_(false),
      prev_had_active_sub_(false)
{
    ros::init(argc, argv, "simple_cmd_vel_mux");
    ROS_INFO_STREAM("simple_cmd_vel_mux : Initialising...");
    nh_ = std::make_unique<ros::NodeHandle>();
    ns_ = ros::this_node::getNamespace();

    // Ensure ros::Time::now() is valid before any CmdVelSub is constructed
    // (matters when /use_sim_time is true and /clock hasn't ticked yet).
    ros::Time::waitForValid();

    while (ros::ok() and not nh_->hasParam(ns_ + "/publisher"))
    {
        ROS_INFO_STREAM("simple_cmd_vel_mux : Waiting for params on: " << ns_ + "/publisher");
        ros::Duration(0.5).sleep();
    }

    nh_->getParam(ns_ + "/publisher/topic", cmd_vel_topic_);
    nh_->getParam(ns_ + "/publisher/rate", rate_val_);
    nh_->param<bool>(ns_ + "/publisher/stop_publishing_on_timeout",
                     stop_publishing_on_timeout_, false);
    ROS_INFO_STREAM("simple_cmd_vel_mux : Output topic: " << cmd_vel_topic_);
    ROS_INFO_STREAM("simple_cmd_vel_mux : Output rate: " << rate_val_);
    ROS_INFO_STREAM("simple_cmd_vel_mux : Stop publishing on timeout: "
                    << (stop_publishing_on_timeout_ ? "true" : "false"));

    cmd_vel_pub_ = nh_->advertise<geometry_msgs::Twist>(cmd_vel_topic_, 100, false);

    while (ros::ok() and not nh_->hasParam(ns_ + "/subscribers"))
    {
        ROS_INFO_STREAM("simple_cmd_vel_mux : Waiting for params on: " << ns_ + "/subscribers");
        ros::Duration(0.5).sleep();
    }

    nh_->getParamNames(all_params_);

    // Extract params under the subscribers namespace
    const std::string sub_param_name_space_(ns_ + "/subscribers/");
    for (const auto& param : all_params_)
    {
        if (param.find(sub_param_name_space_) != std::string::npos)
        {
            subscriber_params_.push_back(param);
        }
    }

    // Extract the unique priorities. Param names look like "<ns>/subscribers/_<priority>/<field>"
    std::vector<unsigned int> priorities_;
    for (const auto& param : subscriber_params_)
    {
        // Chop off the namespace prefix -> "_<priority>/<field>"
        std::string param_name_ = param.substr(sub_param_name_space_.length());

        // Extract the priority between the leading '_' and the next '/'
        const std::size_t slash = param_name_.find('/');
        if (slash == std::string::npos or param_name_.empty() or param_name_[0] != '_')
        {
            ROS_WARN_STREAM("simple_cmd_vel_mux : Skipping unexpected param: " << param);
            continue;
        }
        const std::string priority_str = param_name_.substr(1, slash - 1);

        unsigned int priority_val;
        try
        {
            priority_val = static_cast<unsigned int>(std::stoul(priority_str));
        }
        catch (const std::exception& e)
        {
            ROS_WARN_STREAM("simple_cmd_vel_mux : Could not parse priority from: " << param);
            continue;
        }

        if (std::find(priorities_.begin(), priorities_.end(), priority_val) == priorities_.end())
        {
            priorities_.push_back(priority_val);
        }
    }

    // Sort so that the vector index ordering is deterministic (not used for indexing,
    // but it makes the startup log read in priority order).
    std::sort(priorities_.begin(), priorities_.end());

    // Instantiate the CmdVelSub objects in the cmd_vel_subs_ vector
    cmd_vel_subs_.reserve(priorities_.size());
    for (std::size_t i = 0; i < priorities_.size(); ++i)
    {
        const unsigned int priority_val = priorities_[i];
        const std::string priority_str = std::to_string(priority_val);

        std::string sub_cmd_vel_topic_;
        double sub_cmd_vel_timeout_;
        nh_->getParam(ns_ + "/subscribers/_" + priority_str + "/topic", sub_cmd_vel_topic_);
        nh_->getParam(ns_ + "/subscribers/_" + priority_str + "/time_out", sub_cmd_vel_timeout_);

        cmd_vel_subs_.emplace_back(priority_val, sub_cmd_vel_topic_, ros::Duration(sub_cmd_vel_timeout_));

        cmd_vel_subs_.back().sub_ = nh_->subscribe<geometry_msgs::Twist>(
            sub_cmd_vel_topic_,
            100,
            CmdVelFunctor(i, this)
            );
    }

    ROS_INFO_STREAM("simple_cmd_vel_mux : Initialised with the following subscriptions:");
    for (std::size_t i = 0; i < cmd_vel_subs_.size(); ++i)
    {
        ROS_INFO_STREAM(
            "simple_cmd_vel_mux : Priority: " << cmd_vel_subs_[i].priority_
            << " Topic: " << cmd_vel_subs_[i].topic_
            << " Timeout: " << cmd_vel_subs_[i].timeout_
            );
    }
}


void CmdVelMux::callBack(const geometry_msgs::Twist::ConstPtr& msg, std::size_t index)
{
    ROS_DEBUG_STREAM("simple_cmd_vel_mux : Received message on: " << cmd_vel_subs_[index].topic_);
    cmd_vel_subs_[index].cmd_vel_.linear = msg->linear;
    cmd_vel_subs_[index].cmd_vel_.angular = msg->angular;
    cmd_vel_subs_[index].last_call_ = ros::Time::now();
    cmd_vel_subs_[index].active_ = true;
}


void CmdVelMux::checkPriority()
{
    const CmdVelSub* active_sub_ = nullptr;
    unsigned int active_priority = std::numeric_limits<unsigned int>::max();

    for (auto& sub : cmd_vel_subs_)
    {
        sub.checkTimeout();

        if (sub.active_ and sub.priority_ < active_priority)
        {
            active_sub_ = &sub;
            active_priority = sub.priority_;
        }
    }

    has_active_sub_ = (active_sub_ != nullptr);
    if (has_active_sub_)
    {
        cmd_vel_ = active_sub_->cmd_vel_;
        curr_sub_topic_ = active_sub_->topic_;
    }
    else
    {
        cmd_vel_ = geometry_msgs::Twist();
        curr_sub_topic_ = "NULL";
    }

    if (curr_sub_topic_ != prev_sub_topic_)
    {
        ROS_INFO_STREAM("simple_cmd_vel_mux : Active sub: " << curr_sub_topic_);
        prev_sub_topic_ = curr_sub_topic_;
    }
}


void CmdVelMux::run()
{
    ros::Rate rate_(rate_val_);

    while (ros::ok())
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
            cmd_vel_pub_.publish(cmd_vel_);
        }
        prev_had_active_sub_ = has_active_sub_;

        ros::spinOnce();
        rate_.sleep();
    }
}


int main(int argc, char **argv)
{
    try
    {
        CmdVelMux simple_cmd_vel_mux(argc, argv);
        simple_cmd_vel_mux.run();
    }
    catch (const std::exception& e)
    {
        ROS_ERROR_STREAM(e.what());
        return 1;
    }

    return 0;
}
