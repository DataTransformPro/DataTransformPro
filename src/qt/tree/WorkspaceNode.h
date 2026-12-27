#ifndef DTP_TREENODE_H
#define DTP_TREENODE_H

#include "core/Global.h"

namespace dtp {

// workspace tree items ID codes - enables identifying a node quickly

constexpr size16 NODE_WORKSPACE = 1;
constexpr size16 NODE_DATAFRAME_ALL = 100;
constexpr size16 NODE_DATAFRAME = 101;
constexpr size16 NODE_GROUP_ALL = 200;
constexpr size16 NODE_GROUP = 201;
constexpr size16 NODE_REPORT_ALL = 250;
constexpr size16 NODE_REPORT = 251;
constexpr size16 NODE_GROUP_DATAFRAME = 202;

}  // namespace dtp

#endif
