/* includes //{ */

#include <rclcpp/rclcpp.hpp>

#include <sensor_msgs/msg/image.hpp>

#include <mrs_lib/param_loader.h>
#include <mrs_lib/mutex.h>
#include <mrs_lib/node.h>
#include <mrs_lib/dynparam_mgr.h>

//}

namespace ros2_intra_process_comm
{

/* class Publisher //{ */

class Publisher : public mrs_lib::Node {
public:
  // virtual void onInit();
  Publisher(const rclcpp::NodeOptions &options);

private:
  bool is_initialized_ = false;

  rclcpp::Node::SharedPtr  node_;
  rclcpp::Clock::SharedPtr clock_;

  void initialize();

  // | ------------------------- timers ------------------------- |

  rclcpp::TimerBase::SharedPtr timer_main_;
  void                         timerMain();

  // | ------------------------- params ------------------------- |

  int _n_pubs_;

  std::shared_ptr<mrs_lib::DynparamMgr> dynparam_mgr_;

  struct drs_params
  {
    int rate   = 10;
    int width  = 1920;
    int height = 1080;
    int method = 0;
  };

  void callbackRate(const int &param_value);

  drs_params drs_params_;
  std::mutex mutex_drs_params_;

  // | ----------------------- publishers ----------------------- |

  std::vector<rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr> ph_data_;
};

//}

/* constructor //{ */

Publisher::Publisher(const rclcpp::NodeOptions &options) : mrs_lib::Node("Publisher", options) {
  initialize();
}

//}

/* initialize() //{ */

void Publisher::initialize() {

  node_  = this_node_ptr();
  clock_ = node_->get_clock();

  RCLCPP_INFO(node_->get_logger(), "[%s]: Initializing", node_->get_name());

  auto use_intra = node_->get_node_options().use_intra_process_comms();
  RCLCPP_INFO(node_->get_logger(), "Intra-process comms is: %s", use_intra ? "ON" : "OFF");

  // | ---------- loading ros parameters using mrs_lib ---------- |

  RCLCPP_INFO(node_->get_logger(), "[%s]: loading parameters using ParamLoader", node_->get_name());

  mrs_lib::ParamLoader param_loader(node_, node_->get_name());

  dynparam_mgr_ = std::make_shared<mrs_lib::DynparamMgr>(node_, mutex_drs_params_);

  std::string custom_config_path;
  param_loader.loadParam("custom_config", custom_config_path);

  if (custom_config_path != "") {
    RCLCPP_INFO(node_->get_logger(), "loading custom config '%s", custom_config_path.c_str());
    param_loader.addYamlFile(custom_config_path);
  }

  param_loader.addYamlFileFromParam("config");

  param_loader.loadParam("publisher/n_pubs", _n_pubs_);

  dynparam_mgr_->get_param_provider().copyYamls(param_loader.getParamProvider());

  dynparam_mgr_->register_param("publisher/width", &drs_params_.width);
  dynparam_mgr_->register_param("publisher/height", &drs_params_.height);

  dynparam_mgr_->register_param("publisher/method", &drs_params_.method);

  dynparam_mgr_->register_param("publisher/rate", &drs_params_.rate, mrs_lib::DynparamMgr::range_t<int>(1, 4000),
                                (std::function<void(const int &)>)std::bind(&Publisher::callbackRate, this, std::placeholders::_1));

  if (!param_loader.loadedSuccessfully() || !dynparam_mgr_->loaded_successfully()) {
    RCLCPP_ERROR(node_->get_logger(), "[%s]: parameter loading failure", node_->get_name());
    rclcpp::shutdown();
  }

  // | ----------------------- publishers ----------------------- |

  for (int it = 0; it < _n_pubs_; it++) {

    std::stringstream ss;
    ss << "~/data_" << it << "";

    ph_data_.push_back(node_->create_publisher<sensor_msgs::msg::Image>(ss.str(), rclcpp::SensorDataQoS()));
  }

  // | ------------------------- timers ------------------------- |

  timer_main_ = node_->create_wall_timer(std::chrono::duration<double>(1.0 / (drs_params_.rate)), std::bind(&Publisher::timerMain, this));

  RCLCPP_INFO(node_->get_logger(), "initialized");

  is_initialized_ = true;
}

//}

/* callbackRate() //{ */

void Publisher::callbackRate(const int &param_value) {

  timer_main_->cancel();

  timer_main_ = node_->create_wall_timer(std::chrono::duration<double>(1.0 / (param_value)), std::bind(&Publisher::timerMain, this));

  RCLCPP_INFO(node_->get_logger(), "changed rate to %d", param_value);
}

//}

/* timerMain() //{ */

void Publisher::timerMain() {

  if (!is_initialized_) {
    return;
  }

  auto drs_params = mrs_lib::get_mutexed(mutex_drs_params_, drs_params_);

  for (int i = 0; i < _n_pubs_; i++) {

    switch (drs_params.method) {

      case 0: {

        sensor_msgs::msg::Image msg;

        msg.header.stamp = clock_->now();
        msg.width        = drs_params.width;
        msg.height       = drs_params.height;
        msg.encoding     = "rgb8";
        msg.step         = msg.width * 3;
        msg.data.assign(msg.height * msg.step, 0);

        ph_data_[i]->publish(msg);

        RCLCPP_INFO_THROTTLE(node_->get_logger(), *clock_, 1000, "publishing by value");

        break;
      }

      case 1: {

        auto msg = std::make_unique<sensor_msgs::msg::Image>();

        msg->header.stamp = clock_->now();
        msg->width        = drs_params.width;
        msg->height       = drs_params.height;
        msg->encoding     = "rgb8";
        msg->step         = msg->width * 3;
        msg->data.assign(msg->height * msg->step, 0);

        ph_data_[i]->publish(std::move(msg));

        RCLCPP_INFO_THROTTLE(node_->get_logger(), *clock_, 1000, "publishing by unique ptr");

        break;
      }
    }
  }
}

//}

}  // namespace ros2_intra_process_comm

#include <rclcpp_components/register_node_macro.hpp>
RCLCPP_COMPONENTS_REGISTER_NODE(ros2_intra_process_comm::Publisher)
