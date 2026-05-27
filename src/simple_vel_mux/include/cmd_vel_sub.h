#pragma once
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"


class CmdVelSub
{
    public:
        CmdVelSub(
            unsigned int priority,
            std::string topic,
            rclcpp::Duration timeout,
            rclcpp::Time now
            );

        unsigned int                                                priority_;     // Unique integer; lowest wins
        std::string                                                 topic_;        // The name of the topic
        rclcpp::Duration                                            timeout_;      // Timeout (duration)
        rclcpp::Time                                                last_call_;    // Time of last subscribed message
        bool                                                        active_;       // Whether this subscriber is inside its timeout
        geometry_msgs::msg::Twist                                   cmd_vel_;      // Last received message
        rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr  sub_;          // The subscription

        void                                                        checkTimeout(const rclcpp::Time& now,
                                                                                 const rclcpp::Logger& logger);
};
