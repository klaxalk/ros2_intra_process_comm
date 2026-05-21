cmake_minimum_required(VERSION 3.8)
project(ros2_intra_process_comm)

# set the correct standards
set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(DEPENDENCIES
  mrs_lib
  rclcpp
  rclcpp_components
  mavros_msgs
  std_srvs
)

set(LIBRARIES
  Ros2IntraProcessComm_Publisher
  Ros2IntraProcessComm_Subscriber
  )

foreach(DEP IN LISTS DEPENDENCIES)
  find_package(${DEP} REQUIRED)
endforeach()

include_directories(
  ${mrs_lib_INCLUDE_DIRS}
)

## | ------------------------ publisher ----------------------- |

add_library(Ros2IntraProcessComm_Publisher SHARED 
  src/publisher.cpp
)

ament_target_dependencies(Ros2IntraProcessComm_Publisher
  ${DEPENDENCIES}
)

rclcpp_components_register_nodes(
  Ros2IntraProcessComm_Publisher
  "ros2_intra_process_comm::Publisher"
)

## | ----------------------- subscriber ----------------------- |

add_library(Ros2IntraProcessComm_Subscriber SHARED 
  src/subscriber.cpp
)

ament_target_dependencies(Ros2IntraProcessComm_Subscriber
  ${DEPENDENCIES}
)

rclcpp_components_register_nodes(
  Ros2IntraProcessComm_Subscriber
  "ros2_intra_process_comm::Subscriber"
)

## --------------------------------------------------------------
## |                           Install                          |
## --------------------------------------------------------------

install(TARGETS ${LIBRARIES}
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(
  DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

install(
  DIRECTORY config
  DESTINATION share/${PROJECT_NAME}
)

ament_export_targets(
  export_${PROJECT_NAME} HAS_LIBRARY_TARGET
)

ament_export_dependencies(
  ${DEPENDENCIES}
)

ament_package()
