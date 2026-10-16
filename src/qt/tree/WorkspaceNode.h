#ifndef DTP_TREENODE_H
#define DTP_TREENODE_H

namespace dtp {

// workspace tree items ID codes - enables identifying a node quickly

constexpr unsigned NODE_WORKSPACE = 1;
constexpr unsigned NODE_DATAFRAME_ALL = 100;
constexpr unsigned NODE_DATAFRAME = 101;
constexpr unsigned NODE_GROUP_ALL = 200;
constexpr unsigned NODE_GROUP = 201;
constexpr unsigned NODE_REPORT_ALL = 250;
constexpr unsigned NODE_REPORT = 251;
constexpr unsigned NODE_SCRIPT_ALL = 252;
constexpr unsigned NODE_SCRIPT = 253;
constexpr unsigned NODE_GROUP_DATAFRAME = 202;
constexpr unsigned NODE_TRANSFORM_ALL = 300;
constexpr unsigned NODE_TRANSFORM = 301;

}  // namespace dtp

#endif
