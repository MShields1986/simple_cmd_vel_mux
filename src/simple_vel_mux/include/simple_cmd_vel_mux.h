#pragma once

#include <memory>
#include <string>
#include <vector>

#include "ros/ros.h"
#include "ros/package.h"
#include "geometry_msgs/Twist.h"

#include "cmd_vel_sub.h"


class CmdVelMux
{
    public:
        CmdVelMux(int argc, char **argv);

        void    callBack(const geometry_msgs::Twist::ConstPtr& msg, std::size_t index);
        void    run();


    private:
        void                               checkPriority();

        std::unique_ptr<ros::NodeHandle>   nh_;
        std::string                        ns_;
        int                                rate_val_;
        std::vector<std::string>           all_params_;
        std::vector<std::string>           subscriber_params_;
        std::vector<CmdVelSub>             cmd_vel_subs_;
        ros::Publisher                     cmd_vel_pub_;
        std::string                        cmd_vel_topic_;
        geometry_msgs::Twist               cmd_vel_;
        std::string                        curr_sub_topic_;
        std::string                        prev_sub_topic_;
        bool                               stop_publishing_on_timeout_;
        bool                               has_active_sub_;
        bool                               prev_had_active_sub_;
};
