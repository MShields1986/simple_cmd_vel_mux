#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

#include "cmd_vel_sub.h"


class CmdVelMux : public rclcpp::Node
{
    public:
        CmdVelMux();

        void    callBack(const geometry_msgs::msg::Twist::ConstSharedPtr msg, std::size_t index);

    private:
        void    checkPriority();
        void    tick();

        std::vector<CmdVelSub>                                          cmd_vel_subs_;
        rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr         cmd_vel_pub_;
        rclcpp::TimerBase::SharedPtr                                    timer_;

        std::string                                                     cmd_vel_topic_;
        double                                                          rate_val_;
        geometry_msgs::msg::Twist                                       cmd_vel_;
        std::string                                                     curr_sub_topic_;
        std::string                                                     prev_sub_topic_;
        bool                                                            stop_publishing_on_timeout_;
        bool                                                            has_active_sub_;
        bool                                                            prev_had_active_sub_;
};
