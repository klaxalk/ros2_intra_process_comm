/* includes //{ */

#include <rclcpp/rclcpp.hpp>

#include <sensor_msgs/msg/image.hpp>

#include <mrs_lib/param_loader.h>
#include <mrs_lib/mutex.h>
#include <mrs_lib/node.h>
#include <mrs_lib/subscriber_handler.h>

//}

namespace ros2_intra_process_comm
{

/* class Subscriber //{ */

class Subscriber : public mrs_lib::Node {
public:
  // virtual void onInit();
  Subscriber(const rclcpp::NodeOptions &options);

private:
  bool is_initialized_ = false;

  rclcpp::Node::SharedPtr  node_;
  rclcpp::Clock::SharedPtr clock_;

  rclcpp::CallbackGroup::SharedPtr cbkgrp_subs_;
  rclcpp::CallbackGroup::SharedPtr cbkgrp_sc_;

  void initialize();

  std::mutex mutex_latency_;
  long       latency_ = 0;
  long       counter_ = 0;

  int _n_pubs_;

  // | ----------------------- subscribers ---------------------- |

  std::vector<mrs_lib::SubscriberHandler<sensor_msgs::msg::Image>> sh_data_;

  void callbackData(const sensor_msgs::msg::Image::ConstSharedPtr msg);
};

//}

/* constructor //{ */

Subscriber::Subscriber(const rclcpp::NodeOptions &options) : mrs_lib::Node("MotorDiag", options) {
  initialize();
}

//}

/* initialize() //{ */

void Subscriber::initialize() {

  node_  = this_node_ptr();
  clock_ = node_->get_clock();

  cbkgrp_subs_ = this_node().create_callback_group(rclcpp::CallbackGroupType::Reentrant);

  RCLCPP_INFO(node_->get_logger(), "[%s]: Initializing", node_->get_name());

  auto use_intra = node_->get_node_options().use_intra_process_comms();
  RCLCPP_INFO(node_->get_logger(), "Intra-process comms is: %s", use_intra ? "ON" : "OFF");

  // | ---------- loading ros parameters using mrs_lib ---------- |

  RCLCPP_INFO(node_->get_logger(), "[%s]: loading parameters using ParamLoader", node_->get_name());

  mrs_lib::ParamLoader param_loader(node_, node_->get_name());

  std::string custom_config_path;
  param_loader.loadParam("custom_config", custom_config_path);

  if (custom_config_path != "") {
    RCLCPP_INFO(node_->get_logger(), "loading custom config '%s", custom_config_path.c_str());
    param_loader.addYamlFile(custom_config_path);
  }

  param_loader.addYamlFileFromParam("config");

  param_loader.loadParam("publisher/n_pubs", _n_pubs_);

  if (!param_loader.loadedSuccessfully()) {
    RCLCPP_ERROR(node_->get_logger(), "[%s]: parameter loading failure", node_->get_name());
    rclcpp::shutdown();
  }

  // | ----------------------- subscribers ---------------------- |

  mrs_lib::SubscriberHandlerOptions shopts;
  shopts.node                                = this_node_ptr();
  shopts.no_message_timeout                  = mrs_lib::no_timeout;
  shopts.threadsafe                          = true;
  shopts.autostart                           = true;
  shopts.subscription_options.callback_group = cbkgrp_subs_;
  shopts.qos                                 = rclcpp::SensorDataQoS().durability_volatile();

  for (int it = 0; it < _n_pubs_; it++) {

    std::stringstream ss;
    ss << "/publisher/data_" << it << "";

    sh_data_.push_back(mrs_lib::SubscriberHandler<sensor_msgs::msg::Image>(shopts, ss.str(), &Subscriber::callbackData, this));
  }

  RCLCPP_INFO(node_->get_logger(), "initialized");

  is_initialized_ = true;
}

//}

/* callbackData() //{ */

void Subscriber::callbackData(const sensor_msgs::msg::Image::ConstSharedPtr msg) {

  if (!is_initialized_) {
    return;
  }

  auto latency_us = (clock_->now() - msg->header.stamp).nanoseconds() / 1000;

  {
    std::scoped_lock lock(mutex_latency_);

    latency_ = 0.9 * latency_ + 0.1 * latency_us;
    counter_++;

    RCLCPP_INFO_THROTTLE(node_->get_logger(), *clock_, 1000, "getting data, latency %lu us, counter %lu", latency_, counter_);
  }
}

//}

}  // namespace ros2_intra_process_comm

#include <rclcpp_components/register_node_macro.hpp>
RCLCPP_COMPONENTS_REGISTER_NODE(ros2_intra_process_comm::Subscriber)
