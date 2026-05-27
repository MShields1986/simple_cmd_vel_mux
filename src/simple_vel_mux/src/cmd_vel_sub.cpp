#include "cmd_vel_sub.h"


CmdVelSub::CmdVelSub(
    unsigned int priority,
    std::string topic,
    ros::Duration timeout
    ) : priority_(priority), topic_(topic), timeout_(timeout), last_call_(ros::Time::now()), active_(false)
{
}

void CmdVelSub::checkTimeout()
{
    if (active_ and ros::Time::now() - last_call_ > timeout_)
    {
        active_ = false;
        ROS_INFO_STREAM("simple_cmd_vel_mux : Time out: " << topic_);
    }
}
