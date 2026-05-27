#include "cmd_vel_sub.h"


CmdVelSub::CmdVelSub(
    unsigned int priority,
    std::string topic,
    rclcpp::Duration timeout,
    rclcpp::Time now
    ) : priority_(priority),
        topic_(topic),
        timeout_(timeout),
        last_call_(now),
        active_(false)
{
}

void CmdVelSub::checkTimeout(const rclcpp::Time& now, const rclcpp::Logger& logger)
{
    if (active_ and (now - last_call_) > timeout_)
    {
        active_ = false;
        RCLCPP_INFO_STREAM(logger, "simple_cmd_vel_mux : Time out: " << topic_);
    }
}
