#pragma once
#include <string>

#include "ros/ros.h"
#include "ros/package.h"
#include "geometry_msgs/Twist.h"


class CmdVelSub
{
    public:
        CmdVelSub(
            unsigned int priority,
            std::string topic,
            ros::Duration timeout
            );

        unsigned int           priority_;     // Unique integer from 0, lowest priority, up
        std::string            topic_;        // The name of the topic
        ros::Duration          timeout_;      // Timeout in seconds
        ros::Time              last_call_;    // Time of last subscribed message
        bool                   active_;       // Whether this subscriber is inside its timeout
        geometry_msgs::Twist   cmd_vel_;      // Last received message
        ros::Subscriber        sub_;          // The subscriber object

        void                   checkTimeout();
};
