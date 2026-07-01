#!/bin/python
# -*- coding: utf-8 -*

import dag_schema_pb2
import condition_parser
import argparse
import re
import json
import os
import sys
from google.protobuf.json_format import MessageToJson

RankList = dag_schema_pb2.LoopSchema.ListType.kRankList
RepeatedPtrField = dag_schema_pb2.LoopSchema.ListType.kRepeatedPtrField
StdVector = dag_schema_pb2.LoopSchema.ListType.kStdVector

def parse_args():
    """
    解析命令行参数，并返回包含这些参数的命名空间对象。当前为设置DAG框架图的参数
    """
    parser = argparse.ArgumentParser(description='Arguments for dag_frame.py')

    # 添加参数以及默认值

    parser.add_argument('--graph_names', nargs='+', type=str, help='input 1 or N [Service::interface] to specify  graphs , eg: "ExchangeService::GetAd WebService::/xssshow" if input "all", all graphs would be drawn')
    parser.add_argument('--edge_info',  action='store_true',  help='specify whether show the edges\' [output->input] info')

    # 解析命令行参数
    args = parser.parse_args()

    # 检查是否提供了命令行参数
    if len(sys.argv) == 1:
        #  没有命令行参数
        return None, None
    return args.graph_names, args.edge_info

draw_graph_names, edge_info = parse_args()


"""node 名到 node 对象的词典"""
global_nodes = dict()
global_nodes_order = list()
"""service 绑定的图id"""
global_service_to_graph = dict()
global_service_to_interface= dict()
global_dag_schema = dag_schema_pb2.DagSchema()
base_node_class_name = "Node"

def ConvertAstToProto(ast, proto):
    """
    递归评估抽象语法树（AST）并返回布尔结果。
    :param ast: 抽象语法树（由元组构建的嵌套结构）
    :param context: 变量上下文字典
    :return: 布尔值
    """
    if isinstance(ast, tuple):
        op = ast[0]
        if op == 'and':
            proto.op = dag_schema_pb2.ConditionSchema.OpType.kAnd
            ConvertAstToProto(ast[1], proto.conditions.add())
            ConvertAstToProto(ast[2], proto.conditions.add())
        elif op == 'or':
            proto.op = dag_schema_pb2.ConditionSchema.OpType.kOr
            ConvertAstToProto(ast[1], proto.conditions.add())
            ConvertAstToProto(ast[2], proto.conditions.add())
        elif op == 'not':
            proto.op = dag_schema_pb2.ConditionSchema.OpType.kNot
            ConvertAstToProto(ast[1], proto.conditions.add())
        else:  # 比较运算符
            proto.name = ast[1]
            if op != 'in':
                proto.value = ast[2]
            else:
                for v in ast[2].split(','):
                    proto.values_map[v] = True
            if op == '==':
                proto.op = dag_schema_pb2.ConditionSchema.OpType.kEQ
            elif op == '!=':
                proto.op = dag_schema_pb2.ConditionSchema.OpType.kNE
            elif op == '<':
                proto.op = dag_schema_pb2.ConditionSchema.OpType.kLT
            elif op == '>':
                proto.op = dag_schema_pb2.ConditionSchema.OpType.kBT
            elif op == '<=':
                proto.op = dag_schema_pb2.ConditionSchema.OpType.kLE
            elif op == '>=':
                proto.op = dag_schema_pb2.ConditionSchema.OpType.kBE
            elif op == 'in':
                proto.op = dag_schema_pb2.ConditionSchema.OpType.kIn
        return None # 返回 None

def PascalCaseToSnakeCase(camel_case):
    """大驼峰转蛇形"""
    snake_case = re.sub(r"(?P<key>[A-Z])", r"_\g<key>", camel_case)
    return snake_case.lower().strip('_')

def ServiceInterfaceTemplate():
    return '''void* New${service_name}() { return new ${service_name}Impl(dag_frame_); }
void Release${service_name}(void* srv) { delete reinterpret_cast<${service_name}Impl*>(srv); }'''

def HeaderTemplate():
    return '''#pragma once
#include <string>
#include "${rpc_proto_path}.pb.h"
#include "frame/dag_frame.h"

#include "${dependent_header}"
#include "${component_header}"
#include "${node_header}"

namespace ${namespace} {
${nodes_public_define}

class ${graph_name};
${rpc_header_code}
class ${graph_name} {
  class ${graph_name}Graph : public dag_frame::GraphConstructor {
   public:
    virtual ~${graph_name}Graph() {}
    virtual void Build(dag_frame::GraphOption* option) const;
  };
 public:
  ${graph_name}();
  ~${graph_name}();
  dag_frame::DagFrame* GetDagFrame() { return dag_frame_; }
  ${service_interface_template}
 private:
  dag_frame::DagFrame* dag_frame_ = nullptr;
};
}  // namespace ${end_namespace}'''

def SourceTemplate():
    return '''#include "${header_path}"

#include <string>

#include "glog/logging.h"

namespace ${namespace} {
${register_node}
${graph_gflag_declare}
void ${graph_name}::${graph_name}Graph::Build(dag_frame::GraphOption* option) const {
${add_node}
}
${gflags_define}
${graph_name}::${graph_name}() {
  // dag frame init
  dag_frame::DagFrameOption dag_frame_option;
  dag_frame_option.InstallGraphConstructor<${graph_name}Graph>();
  ${install_component}
  dag_frame_option.graph_num_ = ${graph_num};
  dag_frame_option.thread_num_ = ${thread_num};
  dag_frame_ = new dag_frame::DagFrame();
  dag_frame_->Build(dag_frame_option);
}

${graph_name}::~${graph_name}() {
  if (dag_frame_) {
    dag_frame_->Destroy();
    delete dag_frame_;
    dag_frame_ = nullptr;
  }
}
}  // namespace ${end_namespace}'''

def RpcSourceTemplate():
    return '''void ${proto_service_name}Impl::${rpc_interface}(google::protobuf::RpcController* controller,
${indentation}const ${rpc_request}* request,
${indentation}${rpc_response}* response,
${indentation}Closure* done) {
${default_code}
  if (!request->IsInitialized()) {
    LOG(WARNING) << "request not initialized.";
    done->Run();
    return;
  }
  int32 ret = dag_frame_->Execute(${graph_id}, request, response, done);
  if (ret != dag_frame::kSuccess) {
    LOG(WARNING) << "request execution failed: " << request->ShortDebugString() << " error_code=" << ret;
    done->Run();
  }
}
'''

def NodeInputTemplate(is_const):
    if not is_const:
        return '''static const int k${class_name}${value_interface_type}${value_name} = ${value_index};
inline bool Has${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  return context->Has${value_interface_type}(k${class_name}${value_interface_type}${value_name});
}
inline const ${value_type}& ${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  return context->${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}
inline const ${value_type}& ${class_name}${value_interface_type}${value_name}WithDefault(dag_frame::NodeContext* context, const ${value_type}& value) {
  if (!Has${class_name}${value_interface_type}${value_name}(context)) {
    return value;
  }
  return context->${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}
inline ${value_type}* Mutable${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  return context->Mutable${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}'''
    else:
        return '''static const int k${class_name}${value_interface_type}${value_name} = ${value_index};
inline bool Has${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  return context->Has${value_interface_type}(k${class_name}${value_interface_type}${value_name});
}
inline const ${value_type}& ${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  return context->${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}
inline const ${value_type}& ${class_name}${value_interface_type}${value_name}WithDefault(dag_frame::NodeContext* context, ${value_type}& value) {
  if (!Has${class_name}${value_interface_type}${value_name}(context)) {
    return value;
  }
  return context->${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}'''

def NodeOutputTemplate(is_const):
    if not is_const:
        return '''static const int k${class_name}${value_interface_type}${value_name} = ${value_index};
inline bool Has${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  return context->Has${value_interface_type}(k${class_name}${value_interface_type}${value_name});
}
inline const ${value_type}& ${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  CHECK(Has${class_name}${value_interface_type}${value_name}(context));
  return context->${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}
template <typename... Targs>
inline ${value_type}* Mutable${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context, Targs&&... args) {
  CHECK(Has${class_name}${value_interface_type}${value_name}(context));
  return context->Mutable${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}
inline void Set${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context, const ${value_type}* var) {
  context->Set${value_interface_type}(k${class_name}${value_interface_type}${value_name}, var);
}'''
    else:
        return '''static const int k${class_name}${value_interface_type}${value_name} = ${value_index};
inline bool Has${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  return context->Has${value_interface_type}(k${class_name}${value_interface_type}${value_name});
}
inline const ${value_type}& ${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context) {
  CHECK(Has${class_name}${value_interface_type}${value_name}(context));
  return context->${value_interface_type}<${value_type}>(k${class_name}${value_interface_type}${value_name});
}
inline void Set${class_name}${value_interface_type}${value_name}(dag_frame::NodeContext* context, const ${value_type}* var) {
  context->Set${value_interface_type}(k${class_name}${value_interface_type}${value_name}, var);
}'''

def RpcInterfaceTemplate():
    return '''  virtual void ${rpc_interface}(google::protobuf::RpcController* controller,
${indentation}const ${rpc_request}* request,
${indentation}${rpc_response}* response,
${indentation}Closure* done);'''

def RpcDagToolTemplate():
    return '''inline bool Has${proto_service_name}${rpc_interface}Request(dag_frame::NodeContext* context) {
  return context->HasGraphContextField(0);
}
inline const ${rpc_request}& ${proto_service_name}${rpc_interface}Request(dag_frame::NodeContext* context) {
  return context->GraphContextField<${rpc_request}>(0);
}
inline bool Has${proto_service_name}${rpc_interface}Response(dag_frame::NodeContext* context) {
  return context->HasGraphContextField(1);
}
inline ${rpc_response}* ${proto_service_name}${rpc_interface}Response(dag_frame::NodeContext* context) {
  return context->HasGraphContextField(1) ? context->MutableGraphContextField<${rpc_response}>(1) : nullptr;
}
inline bool Has${proto_service_name}${rpc_interface}Closure(dag_frame::NodeContext* context) {
  return context->HasGraphContextField(2);
}
inline ::Closure* ${proto_service_name}${rpc_interface}Closure(dag_frame::NodeContext* context) {
  return context->HasGraphContextField(2) ? context->MutableGraphContextField<::Closure>(2) : nullptr;
}'''

def RpcHeaderTemplate():
    return '''class ${proto_service_name}Impl : public ${proto_service_namespace}::${proto_service_name} {
 public:
  explicit ${proto_service_name}Impl(dag_frame::DagFrame* dag_frame) : dag_frame_(dag_frame) {}
${rpc_interface_template}
 private:
  dag_frame::DagFrame* dag_frame_ = nullptr;
};
namespace dag_tool {
${rpc_dag_tool_template}
}  // namespace dag_tool'''

def UTHeaderTemplate():
    return '''#pragma once
#include <string>
#include "gtest/gtest.h"
#include "gtest/gtest-death-test.h"

#include "${header_path}"

namespace ${namespace} {
class ${graph_name}Test : public testing::Test {
 public:
  void MockNodes() {
${mock_nodes}
  }
${ut_func}
${node_and_context}
  void MockDagFrame() {
    SetDagFrame();
    CHECK(dag_frame_->GetGraph(&graph_));
    CHECK(graph_ != nullptr);
    MockNodes();
  }
  // 通过节点名获取节点
  const dag_frame::Node* GetNodeByName(const std::string& name) const {
    return graph_->FindNodeByName(name);
  }
  template<typename T>
  const T* GetNodeByName(const std::string& name) const {
    return static_cast<const T*>(graph_->FindNodeByName(name));
  }
  void SetDagFrame() {
    dag_frame_ = &GetDagFrame();
  }
  // get dag frame
  static dag_frame::DagFrame& GetDagFrame() {
    static ${graph_name} inst;
    return *inst.GetDagFrame();
  }
  template <typename TGraphData>
  TGraphData* GetGraphData() {
    return graph_->graph_context_.GetGraphData<TGraphData>();
  }
  dag_frame::Graph* graph_ = nullptr;
  dag_frame::DagFrame* dag_frame_ = nullptr;
};
}  // namespace ${end_namespace}'''

def UTSourceTemplate():
    return '''#include "${ut_header_path}"
#define private public
#define protected public
#include <string>

namespace ${namespace} {
void ${graph_name}Test::MockNodes() {
${mock_nodes}
}
void ${graph_name}Test::MockDagFrame() {
  SetDagFrame();
  CHECK(dag_frame_->GetGraph(&graph_));
  CHECK(graph_ != nullptr);
  MockNodes();
}
}  // namespace ${end_namespace}'''

def CheckHeader(path, class_name, error_log=''):
    """检查头文件
    Args:
        path: 头文件路径
        class_name: 需要用到的类名
        error_log: check 失败时需要输出的错误日志
    """
    if not path.endswith('.h'):
        print('Error: ' + path + ' is not a header')
        exit(2)
    f = open(path, 'r')
    lines = f.readlines()
    pattern = re.compile('//.*')
    for l in lines:
        if pattern.findall(l):
            continue
        if 'class ' + class_name in l:
            return
        elif 'EXP_VARS_DECLARE_BEGIN' in l:
            return
    if len(error_log) > 0:
        print('Error: ' + error_log)
    else:
        print('Error: Not found ' + class_name + ' in ' + path)
    exit(3)

def CheckProto(path, class_name, error_log=''):
    """检查proto文件
    Args:
        path: proto文件路径
        class_name: 需要用到的message名
        error_log: check 失败时需要输出的错误日志
    """
    if not path.endswith('.proto'):
        print('Error: ' + path + ' is not a proto')
        exit(2)
    f = open(path, 'r')
    lines = f.readlines()
    pattern = re.compile('//.*')
    for l in lines:
        if pattern.findall(l):
            continue
        if 'message ' + class_name in l:
            return
    if len(error_log) > 0:
        print('Error: ' + error_log)
    else:
        print('Error: Not found ' + class_name + ' in ' + path)
    exit(3)

def GetProtoNamespace(path):
    """从proto文件获取package参数
    Args:
        path: proto文件路径
    Returns:
        proto中package转为c++中的namespace
    """
    f = open(path, 'r')
    lines = f.readlines()
    pattern = re.compile('//.*')
    for l in lines:
        if pattern.findall(l):
            continue
        if l.startswith('package'):
            package_re = re.compile('package ')
            tmp = re.sub(package_re, "" ,l).strip(';\n').split('.')
            return '::' + '::'.join(tmp)
    return ''

def GetProtoRequestResponse(service, path, ns, interface):
    """从proto文件获取rpc的request和response类型
    Args:
        service: rpc service
        path: proto文件路径
        ns: namespace
        interface: rpc interface
    Returns:
        request和response类型的二元数组
    """
    f = open(path, 'r')
    lines = f.readlines()
    pattern = re.compile('//.*')
    rpc_line = ''
    for i in range(len(lines)):
        if pattern.findall(lines[i]):
            continue
        interface_pattern = ' ' + interface + '('
        if 'rpc' in lines[i] and interface_pattern in lines[i]:
            rpc_line = lines[i].strip(';\n')
            if 'returns' not in lines[i]:
                if 'returns' not in lines[i+1]:
                    print('Error: Invalid rpc interface: ' + interface + ' path:' + path)
                    exit(7)
                else:
                    rpc_line = rpc_line + lines[i+1].strip(';\n')
    if rpc_line is '':
        print('Error: Not found rpc interface: ' + interface + ' path:' + path)
        exit(8)
    tmp = re.split('[()]', rpc_line)
    if len(tmp) != 5:
        print('Error: Invalid rpc interface: ' + interface + ' path:' + path)
        exit(9)
    if ns:
        tmp[1] = ns + '::' + tmp[1]
        tmp[3] = ns + '::' + tmp[3]
    if global_service_to_graph.has_key(service + '::' + interface):
        if global_service_to_graph[service + '::' + interface].req_type_:
            tmp[1] = global_service_to_graph[service + '::' + interface].req_type_
        if global_service_to_graph[service + '::' + interface].resp_type_:
            tmp[3] = global_service_to_graph[service + '::' + interface].resp_type_
    return [tmp[1], tmp[3]]

class Node(object):
    """用于定义一个Node"""
    def __init__(self, class_name, node_name):
        """Initializes the instance
        Args:
            class_name: node 的c++ 类名
            node_name: 为node指定一个唯一命名
        """
        self.class_name_ = class_name
        self.namespace_ = ''
        if class_name == base_node_class_name or class_name == "":
            self.class_name_ = base_node_class_name
            self.namespace_ = 'dag_frame::'
        self.name_ = node_name
        self.inputs_dict_ = dict()
        self.inputs_ = list()
        self.outputs_dict_ = dict()
        self.outputs_ = list()
        self.attrs_dict_ = dict()
        self.attrs_ = list()
        global_nodes[node_name] = self
        global_nodes_order.append(node_name)
        self.node_schema_ = None
        self.schema_obj_ = None
        self.schema_obj_stack_ = []
        self.condition_id_ = 0

    def Input(self, name, type, required = False):
        """定义一个node的输入
        Args:
            name: 输入的名字
            type: 输入的类型
            required: 是否为必要的输入，True:必要 False:非必要
                      当没有获取到必要的input时，会跳过此节点的执行，直接执行下一个节点
        Returns:
            返回 node 对象
        """
        if self.inputs_dict_.has_key(name):
            print('Error: Repeat input: ' + name)
            exit(1)
        self.inputs_dict_[name] = (name, type, required)
        self.inputs_.append([name, type, required])
        return self

    def Output(self, name, type):
        """定义一个node的输出
        Args:
            name: 输出的名字
            type: 输出的类型,需要和指定的输入类型相同
        Returns:
            返回 node 对象
        """
        if self.outputs_dict_.has_key(name):
            print('Error: Repeat output: ' + name)
            exit(1)
        self.outputs_dict_[name] = (name, type)
        self.outputs_.append([name, type, self.name_, len(self.outputs_)])
        return self

    def Attr(self, name, value):
        """定义一个node的属性
        Args:
            name: 属性的名字
            value: 属性的默认值
        Returns:
            返回 node 对象
        """
        if self.attrs_dict_.has_key(name):
            print('Error: Repeat attr: ' + name)
            exit(1)
        attr_type = 'Int'
        if isinstance(value, str):
            attr_type = 'String'
        elif isinstance(value, bool):
            attr_type = 'Bool'
        elif isinstance(value, float):
            attr_type = 'Double'
        else:
            attr_type = 'Int'
        self.attrs_dict_[name] = (name, value, attr_type)
        self.attrs_.append([name, value, attr_type])
        return self

    def _is_op_node(self):
        return self.node_schema_ is not None and self.class_name_ == base_node_class_name

    def _init_node_schema(self):
        if not self.node_schema_:
            self.node_schema_ = global_dag_schema.nodes.add()
            self.node_schema_.node_name = self.name_
            self.schema_obj_ = self.node_schema_
            self.schema_obj_stack_.append(self.node_schema_)

    def _add_condition_function(self):
        self._init_node_schema()
        # 取出栈顶元素
        schema_obj = self.schema_obj_stack_[-1]
        schema_obj = schema_obj.condition_functions.add()
        # 入栈
        self.schema_obj_stack_.append(schema_obj)
        return schema_obj

    def _add_condition(self, conditions):
        schema_obj = self._add_condition_function()
        if conditions is None:
            return self
        schema_obj.id = self.condition_id_
        ast = condition_parser.parse_condition(conditions)
        #print(ast)
        ConvertAstToProto(ast, schema_obj.conditions)
        return self

    def _add_loop(self, loop_type, list_type, list_name, value):
        schema_obj = self._add_condition_function()
        schema_obj.loop.loop_type = loop_type
        schema_obj.loop.list_type = list_type
        schema_obj.loop.list_name = list_name
        schema_obj.loop.value = value
        return self

    def End(self):
        self.schema_obj_stack_.pop()
        return self

    def For(self, list_type, list_name, value):
        self._add_loop(dag_schema_pb2.LoopSchema.LoopType.kFor, list_type, list_name, value)
        return self

    def If(self, conditions):
        self.condition_id_ += 1
        self._add_condition(conditions)
        return self

    def ElseIf(self, conditions):
        self.End()
        return self._add_condition(conditions)

    def Else(self):
        return self.ElseIf('')

    def _add_op(self, op_name):
        self._init_node_schema()
        # schema_obj_stack_ 大小为 1 , 说明当前 node 的 schema 还在首层
        # 首层 schema 需要创建 conditions_fucntions
        if len(self.schema_obj_stack_) == 1:
            # 下面几种情况需要新创建一个 condition_functions
            # 1. 当前 node schema 为空
            # 2. 上一个 condition_functions 带条件
            # 3. 上一个 condition_functions 是 for 循环
            if len(self.schema_obj_stack_[-1].condition_functions) == 0 \
                    or self.schema_obj_stack_[-1].condition_functions[-1].id > 0 \
                    or self.schema_obj_stack_[-1].condition_functions[-1].loop.loop_type > 0:
                self._add_condition(None)
                self.End()
            op_pb = self.schema_obj_stack_[-1].condition_functions[-1].ops.add()
        else:
            # 非首层 schema, 直接在最后一个 conditions_functions 添加算子
            op_pb = self.schema_obj_stack_[-1].ops.add()
        op_pb.name = global_dag_schema.namespace + op_name
        return self

    def Op(self, op_name):
        return self._add_op(op_name)

class SubGraph:
    """子图的定义"""
    def __init__(self):
        self.paras_ = list()
        self.start_node_ = None
        self.end_node_ = None
    def add_node(self, node, *args):
        """为图添加节点
        Args:
            node : node 对象
            *args : node 的 input
        Returns:
            node 输出的数组
        """
        if not self.start_node_:
            self.start_node_ = node
        else:
            self.end_node_ = node
            para = list()
            para.append(node)
            para.extend(list(args))
            self.paras_.append(para)
        return node.outputs_

class Graph:
    """图的定义"""
    def __init__(self, index):
        """Initializes the instance
        Args:
            index : 图的 id
        """
        self.graph_edges_ = []
        self.nodes_ = set()
        self.index_ = index
        self.condition_graph_ = list()
        self.condition_ = ''
        self.def_condition_gflag_ = True
        self.req_type_ = None
        self.resp_type_ = None
        self.default_code_ = []
        # 保存所有的edge(output_name : inputname) to_dot使用
        self.named_edges_ = []
    def create_condition_graph(self):
        """创建一个带条件的图
        Returns:
           Graph: 图对象
        """
        index = len(self.condition_graph_)
        self.condition_graph_.append(Graph(self.index_))
        return self.condition_graph_[index]
    def add_condition(self, flag, need_def = True):
        """设置图的执行条件
        Args:
            flag : 指定gflag，当gflag为true时执行图
            need_def: 是否需要生成gflag的定义代码
        """
        self.condition_ = flag
        self.def_condition_gflag_ = need_def
        return self
    def add_sub_graph(self, sub_graph, *args):
        """为子图添加子图
        Args:
            sub_graph: 子图对象
            *args : node 的 input
        Returns:
            子图输出的数组
        """
        self.add_node(sub_graph.start_node_, *args)
        for para in sub_graph.paras_:
            self.add_node(*para)
        return sub_graph.end_node_.outputs_
    def add_node(self, node, *args):
        """为图添加节点
        Args:
            node : node 对象
            *args : node 的 input
        Returns:
            node 输出的数组
        """
        if node.name_ in self.nodes_:
            print "Error: Repeated add node " + node.name_
            exit(1)
        self.nodes_.add(node.name_)
        if len(args) != len(node.inputs_):
            # 检查输入参数数量是否足够
            print('Error: Node:'+ node.name_ + ' Need input num:' + str(len(node.inputs_)) + ' but actual input num:' + str(len(args)))
            exit(5)
        for i in range(len(args)):
            # 检查输入类型
            if not args[i]:
                continue
            if args[i][1] != node.inputs_[i][1]:
                print('Error: Node:'+ node.name_ + ' input:' + node.inputs_[i][0] + ' type not match, expect type:'\
                        + node.inputs_[i][1] + ' actual type:' + args[i][1])
                exit(6)
            self.graph_edges_.append(args[i][2] + ":" + str(args[i][3]) + ":" + node.name_ + ":" + str(i))
            self.named_edges_.append([args[i][0] , node.inputs_[i][0]])
        if not args:
            self.graph_edges_.append(node.name_)
            self.named_edges_.append("start node") # useless, for index alignment
        return node.outputs_
    def bind(self, service, interface, req_type = None, resp_type = None):
        """为图绑定 service 和 interface
        Args:
            service : service name
            interface: rpc interface or http interface
            req_type: 指定 rpc 请求的类型，不指定则从proto文件中推倒类型
            resp_type: 指定 rpc 返回的类型，不指定则从proto文件中推倒类型
        """
        global_service_to_graph[service + '::' + interface] = self
        self.req_type_ = req_type
        self.resp_type_ = resp_type
        if not global_service_to_interface.has_key(service):
            global_service_to_interface[service] = set()
        global_service_to_interface[service].add(interface)
        return self
    def create_code(self, indent, graph_id):
        """生成图代码
        Args:
            indent: 代码缩进的空格数量
            graph_id: 图 id
        """
        codes = list()
        # create edge
        for edge_info in self.graph_edges_:
            edge = edge_info.split(":")
            if len(edge) is 1:
                codes.append(' ' * (indent + 4) + "option->AddStartNode(" + str(graph_id) + ", \"" + edge[0] + "\");")
            else:
                codes.append(' ' * (indent + 4) + "option->AddEdge(" + str(graph_id) + ", \"" + edge[0] + "\", " + edge[1] + ", \"" + edge[2] + "\", " + edge[3]+ ");")
        return codes
    def add_default_code(self, default_code):
        self.default_code_ = default_code.strip().split('\n')

class GraphCreater:
    """图生成器"""
    def __init__(self, graph_name, namespace, path, graph_num, thread_num):
        """Initializes the instance
        Args:
            graph_name: 图的名字，会生成 graph_name 的类，一般命名以DagFrame 结尾
            namespace: 生成代码的命名空间，一般和业务代码的namespace一致
            path: 生成代码的路径，会产出一个graph_name.cc 和 graph_name.h
            graph_num: 对象池大小，支持指定具体值和gflag
                        eg: 输入 'abcd=10'，代码会生成FLAGS_abcd 的 gflag，可以通过gflag调整参数
                            输入 10, 直接指定graph_num为 10，无法在运行时调整
            thread_num : 线程池大小,支持指定具体值和gflag, eg: 参考graph_num输入
        """
        self.namespace_ = namespace.split('.')
        if self.namespace_:
            global_dag_schema.namespace = '::'.join(self.namespace_) + '::'
        self.graph_name_ = graph_name + 'DagFrame'
        self.graphs_ = list()
        self.path_ = os.path.join(path, PascalCaseToSnakeCase(self.graph_name_))
        self.so_path_ = os.path.join(path, PascalCaseToSnakeCase(graph_name) + '_dag_so_export')
        self.schema_path_ = os.path.join(path, PascalCaseToSnakeCase(graph_name) + '_dag_schema.txt')
        self.ut_path_ = os.path.join(path, PascalCaseToSnakeCase(graph_name) + '_dag_test')
        self.ut_path_ = os.path.join(path, PascalCaseToSnakeCase(graph_name) + '_dag_test')
        self.code_ = list()
        self.rpc_services_ = list(list())
        self.gflags_ = list()
        self.has_rpc_ = False
        self.graph_num_ = self.convert_gflag('int32', graph_num, '图对象池大小')
        self.thread_num_ = self.convert_gflag('int32', thread_num, '图线程池大小')
        self.component_codes_ = list()
        self.component_headers_ = set()
        self.node_path_ = ''
        self.dependent_headers_ = set()

    def set_node_path(self, node_path):
        """设置node代码目录
        Args:
            node_path : node 代码目录
        """
        self.node_path_ = node_path
        return self

    def add_dependent_header(self, header_path):
        """添加依赖的头文件
        Args:
            header_path : header 路径
        """
        self.dependent_headers_.add(header_path)
        return self

    def install_exp_var(self, path):
        """安装 exp var 实验变量组建
        Args:
            path : exp_var 头文件路径
        """
        CheckHeader(path, '', "Not a exp var header")
        self.component_headers_.add(path)
        self.component_codes_.append('dag_frame_option.InstallExpVars<DagExpVars>();')

    def install_tracker(self, path, class_name):
        """安装 trace 组建
        Args:
            path : trace 头文件路径
            class_name : 业务模块中 trace 的类名
        """
        CheckHeader(path, class_name.split('::')[-1])
        self.component_headers_.add(path)
        self.component_codes_.append('dag_frame_option.InstallTracker<' + class_name + '>();')

    def install_logger(self, path = '', message_name = '', severity = 0, prefix = '', format = 0, sampling_ratio = 100):
        """安装日志组建
        Args:
            path : 日志 proto 路径
            message_name : proto 中日志的 message 名
            severity : 日志等级 0:INFO 1:WARNING 2:ERROR
            prefix : 日志前缀
            format : 日志输出格式 0 : json
            sampling_ratio : 日志采样比例
        """
        # 兼容老版本 logger
        if path == '':
            self.component_codes_.append('dag_frame_option.InstallLogger();')
            return
        CheckProto(path, message_name)
        message_name = GetProtoNamespace(path) + '::' + message_name
        self.component_headers_.add(path.replace('.proto', '.pb.h'))
        self.component_codes_.append('dag_frame::ProtoLoggerOption proto_logger_option;')
        self.component_codes_.append('proto_logger_option.severity = ' + str(severity) + ';')
        self.component_codes_.append('''proto_logger_option.prefix = "''' + prefix + '''";''')
        self.component_codes_.append('proto_logger_option.format = ' + str(format)+ ';')
        self.component_codes_.append('proto_logger_option.sampling_ratio = ' + str(sampling_ratio)+ ';')
        self.component_codes_.append('dag_frame_option.InstallProtoLogger<' + message_name + '>(proto_logger_option);')

    def create_rpc(self, service_name, proto_file, is_so_interface):
        """创建 rpc service
        Args:
            service_name : proto 中的 service name
            proto_file: proto 的路径
            is_so_interface : 是否需要生成so的interface
        """
        self.rpc_services_.append(("rpc", is_so_interface, service_name, proto_file, GetProtoNamespace(proto_file)))
        self.has_rpc_ = True

    def create_graph(self):
        """创建一个图"""
        index = len(self.graphs_)
        self.graphs_.append(Graph(index))
        return self.graphs_[index]

    def create_sub_graph(self):
        """创建一个图"""
        return SubGraph()

    def create(self):
        """生成图代码"""
        self.create_h()
        self.create_cc()
        self.create_ut()
        self.create_schema()
        # 生成dot图
        self.create_dot()

    def add_code(self, indent, code):
        """添加一行代码
        Args:
            indent: 代码缩进的空格数量
            code: 代码内容
        """
        prefix = ' ' * indent
        self.code_.append(prefix + self.replace_base_macro(code))

    def convert_gflag(self, type, value, comment):
        """将输入转化为gflag
        Args:
            type: gflag类型，eg: int32, bool, string, double
            value: 输入值，eg: 'abc=10',会生成FLAGS_abc的gflag，默认值为10
            comment: gflag 的注释
        """
        if isinstance(value, str):
            tmp = value.split('=')
            if len(tmp) != 2:
                print('Error: Invalid parameter = ' + value)
                exit(11)
            self.gflags_.append([type, tmp[0], tmp[1], comment])
            return 'FLAGS_' + tmp[0]
        return str(value)

    def replace_base_macro(self, code):
        """替换基础的宏
        Args:
            code: 需要宏替换的代码内容
        """
        return code.replace("${graph_name}", self.graph_name_).replace("${header_path}", self.path_ + ".h")

    def _is_pure_op_node(self, node):
        return node._is_op_node()

    def replace_macro(self, code):
        """替换宏
        Args:
            code: 需要宏替换的代码内容
        """
        if "${namespace}" in code:
            for namespace in self.namespace_:
                if namespace:
                    self.add_code(0, code.replace("${namespace}", namespace))
        elif "${end_namespace}" in code:
            for namespace in reversed(self.namespace_):
                if namespace:
                    self.add_code(0, code.replace("${end_namespace}", namespace))
        elif "${rpc_header_code}" in code:
            for rpc_config in self.rpc_services_:
                if not global_service_to_interface.has_key(rpc_config[2]):
                    print('Error: no bidding graph, service:' + rpc_config[2])
                    exit(10)
                interfaces = sorted(global_service_to_interface[rpc_config[2]])
                for rpc_code in RpcHeaderTemplate().split('\n'):
                    if '${rpc_interface_template}' in rpc_code:
                        for interface in interfaces:
                            for interface_code in RpcInterfaceTemplate().split('\n'):
                                indentation = 0
                                if '${indentation}' in interface_code:
                                    indentation =  16 + len(interface)
                                rpc_params = GetProtoRequestResponse(rpc_config[2], rpc_config[3], rpc_config[4], interface)
                                self.add_code(indentation, interface_code.replace("${proto_service_name}", rpc_config[2])\
                                        .replace("${rpc_interface}", interface)\
                                        .replace("${rpc_request}", rpc_params[0])\
                                        .replace("${rpc_response}", rpc_params[1])\
                                        .replace("${proto_service_namespace}", rpc_config[4])\
                                        .replace("${indentation}", ''))
                    elif '${rpc_dag_tool_template}' in rpc_code:
                        for interface in interfaces:
                            rpc_params = GetProtoRequestResponse(rpc_config[2], rpc_config[3], rpc_config[4], interface)
                            for interface_code in RpcDagToolTemplate().split('\n'):
                                self.add_code(0, interface_code.replace("${proto_service_name}", rpc_config[2])\
                                        .replace("${rpc_interface}", interface)\
                                        .replace("${rpc_request}", rpc_params[0])\
                                        .replace("${rpc_response}", rpc_params[1])\
                                        .replace("${proto_service_namespace}", rpc_config[4]))
                    else:
                        self.add_code(0, rpc_code.replace("${proto_service_name}", rpc_config[2])\
                                .replace("${proto_service_namespace}", rpc_config[4]))
        elif "${rpc_source_code}" in code:
            for rpc_config in self.rpc_services_:
                if not global_service_to_interface.has_key(rpc_config[2]):
                    print('Error: no bidding graph, service:' + rpc_config[2])
                    exit(10)
                interfaces = sorted(global_service_to_interface[rpc_config[2]])
                for interface in interfaces:
                    key = rpc_config[2] + '::' + interface
                    if not global_service_to_graph.has_key(key):
                        print('Error: no bidding graph, key:' + key)
                        exit(10)
                    graph = global_service_to_graph[key]
                    graph_id = graph.index_
                    rpc_params = GetProtoRequestResponse(rpc_config[2], rpc_config[3], rpc_config[4], interface)
                    for rpc_code in RpcSourceTemplate().split('\n'):
                        indentation = 0
                        if '${indentation}' in rpc_code:
                            indentation =  12 + len(rpc_config[2]) + len(interface)
                        if '${default_code}' in rpc_code:
                            if graph.default_code_:
                                self.add_code(2, "// default code")
                            for default_code in graph.default_code_:
                                self.add_code(2, default_code)
                            if graph.default_code_:
                                self.add_code(2, "// end default code")
                                self.add_code(0, "")
                            continue
                        self.add_code(indentation, rpc_code.replace("${graph_id}", str(graph_id))\
                                .replace("${proto_service_name}", rpc_config[2])\
                                .replace("${rpc_interface}", interface)\
                                .replace("${rpc_request}", rpc_params[0])\
                                .replace("${rpc_response}", rpc_params[1])\
                                .replace("${proto_service_namespace}", rpc_config[4])\
                                .replace("${indentation}", ''))
        elif "${service_interface_template}" in code:
            dedup_set = set()
            for config in self.rpc_services_:
                dedup_key = config[2]
                if dedup_key in dedup_set:
                    continue
                dedup_set.add(dedup_key)
                for rpc_code in ServiceInterfaceTemplate().split('\n'):
                    self.add_code(2, rpc_code.replace("${service_name}", config[2]))
        elif "${rpc_proto_path}" in code:
            #if self.has_rpc_:
            #    self.add_code(0, '''#include "net/rpc/rpc.h"''')
            dedup_set = set()
            for rpc_config in self.rpc_services_:
                if rpc_config[3] in dedup_set:
                    continue
                dedup_set.add(rpc_config[3])
                self.add_code(0, code.replace("${rpc_proto_path}", rpc_config[3].split('.proto')[0]))
        elif "${register_node}" in code:
            for n in global_nodes_order:
                node = global_nodes[n]
                lines = list()
                lines.append('REGISTER_NODE(' + node.namespace_ + node.class_name_ + ', ' + node.name_ + ')')
                for input in node.inputs_:
                    lines.append('''.Input("''' + input[0] + '''", "''' + input[1] + '''", ''' + str(input[2]).lower() + ')')
                for output in node.outputs_:
                    lines.append('''.Output("''' + output[0] + '''", "''' + output[1] + '''")''')
                for attr in node.attrs_:
                    if isinstance(attr[1], str):
                        lines.append('''.Attr("''' + attr[0] + '''", "''' + attr[1] + '''")''')
                    elif isinstance(attr[1], bool):
                        lines.append('''.Attr("''' + attr[0] + '''", ''' + str(attr[1]).lower() + ''')''')
                    else:
                        lines.append('''.Attr("''' + attr[0] + '''", ''' + str(attr[1]) + ''')''')

                lines[-1] = lines[-1] + ";"
                for line in lines:
                    self.add_code(0, line)
                self.add_code(0, '')
        elif "${node_header}" in code:
            # 添加 node c++定义的头文件路径
            path_set = set()
            for node_name, node in global_nodes.items():
                if node.class_name_ == base_node_class_name:
                    continue
                node_path = os.path.join(self.node_path_, PascalCaseToSnakeCase(node.class_name_) + '.h')
                if node_path in path_set:
                    continue
                path_set.add(node_path)
                CheckHeader(node_path, node.class_name_)
                self.add_code(0, code.replace("${node_header}", node_path))
        elif "${graph_gflag_declare}" in code:
            for graph in self.graphs_:
                for condition_graph in graph.condition_graph_:
                    if condition_graph.def_condition_gflag_:
                        self.add_code(0, 'DEFINE_bool(' + condition_graph.condition_ + ''', false, "");''')
                    else:
                        self.add_code(0, 'DECLARE_bool(' + condition_graph.condition_ + ''');''')
        elif "${add_node}" in code:
            graph_id = 0
            for graph in self.graphs_:
                self.add_code(2, "// graph " + str(graph_id))
                self.add_code(2, "{")
                if len(graph.condition_graph_) > 0:
                    first_condition = True
                    for condition_graph in graph.condition_graph_:
                        if first_condition:
                            first_condition = False
                            self.add_code(4, "if (FLAGS_"+ condition_graph.condition_ + ") {")
                        else:
                            self.add_code(4, "} else if (FLAGS_"+ condition_graph.condition_ + ") {")
                        self.code_ = self.code_ + condition_graph.create_code(2, graph_id)
                    self.add_code(4, "} else {")
                    self.code_ = self.code_ + graph.create_code(2, graph_id)
                    self.add_code(4, "}")
                else:
                    self.code_ = self.code_ + graph.create_code(0, graph_id)
                self.add_code(2, "}")
                graph_id += 1
        elif "${install_component}" in code:
            for l in self.component_codes_:
                self.add_code(0, code.replace("${install_component}", l))
        elif "${dependent_header}" in code:
            for l in self.dependent_headers_:
                self.add_code(0, code.replace("${dependent_header}", l))
        elif "${component_header}" in code:
            for l in self.component_headers_:
                self.add_code(0, code.replace("${component_header}", l))
        elif "${gflags_define}" in code:
            for flag in self.gflags_:
                self.add_code(0, 'DEFINE_' + flag[0] + '(' + flag[1] + ', ' + flag[2] + ''', "''' + flag[3] + '''");''')
        elif "${graph_num}" in code:
            self.add_code(0, code.replace("${graph_num}", self.graph_num_))
        elif "${thread_num}" in code:
            self.add_code(0, code.replace("${thread_num}", self.thread_num_))
        elif "${nodes_public_define}" in code:
            dedup_set = set()
            self.add_code(0, 'namespace dag_tool {')
            for n in global_nodes_order:
                node = global_nodes[n]
                if self._is_pure_op_node(node):
                    continue
                if node.class_name_ in dedup_set:
                    continue
                dedup_set.add(node.class_name_)
                self.add_code(0, '// static values define: ' + node.class_name_)
                for i in xrange(len(node.inputs_)):
                    is_const = False
                    value_type = node.inputs_[i][1]
                    if value_type.startswith('const '):
                        is_const = True
                        value_type = value_type[6:]
                    for tmp in NodeInputTemplate(is_const).split('\n'):
                        self.add_code(0, self.replace_base_macro(tmp)\
                                .replace("${class_name}", node.class_name_)\
                                .replace("${value_interface_type}", 'Input')\
                                .replace("${value_name}", node.inputs_[i][0])\
                                .replace("${value_type}", value_type)\
                                .replace("${value_index}", str(i)))
                for i in xrange(len(node.outputs_)):
                    is_const = False
                    value_type = node.outputs_[i][1]
                    if value_type.startswith('const '):
                        is_const = True
                        value_type = value_type[6:]
                    for tmp in NodeOutputTemplate(is_const).split('\n'):
                        self.add_code(0, self.replace_base_macro(tmp)\
                                .replace("${class_name}", node.class_name_)\
                                .replace("${value_interface_type}", 'Output')\
                                .replace("${value_name}", node.outputs_[i][0])\
                                .replace("${value_type}", value_type)\
                                .replace("${value_index}", str(i)))
                for i in xrange(len(node.attrs_)):
                    self.add_code(0, 'static const int k' + node.class_name_ + 'Attr' + node.attrs_[i][0] + ' = ' + str(i) + ';')
            self.add_code(0, '}  // namespace dag_tool')
        elif "${mock_nodes}" in code:
            dedup_set = set()
            for n in global_nodes_order:
                node = global_nodes[n]
                if node.class_name_ in dedup_set:
                    continue
                dedup_set.add(node.class_name_)
                template = '''${node_name}_node_ = GetNodeByName<${class_name}>("${node_name}");'''
                self.add_code(4, template.replace("${node_name}", node.name_)\
                              .replace("${class_name}", node.namespace_ + node.class_name_))
                template = '''${node_name}_context_ = graph_->FindNodeContextByName("${node_name}");'''
                self.add_code(4, template.replace("${node_name}", node.name_)\
                              .replace("${class_name}", node.namespace_ + node.class_name_))
            if False:
                dedup_set = set()
                for n in global_nodes_order:
                    node = global_nodes[n]
                    if node.class_name_ in dedup_set:
                        continue
                    dedup_set.add(node.class_name_)
                    template = '''${value_type} static_${node_name}_${value_name};
Set${class_name}${value_interface_type}${value_name}(static_${node_name}_${value_name});'''
                    for i in xrange(len(node.inputs_)):
                        value_type = node.inputs_[i][1]
                        if value_type.startswith('const '):
                            value_type = value_type[6:]
                        for tmp in template.split('\n'):
                            self.add_code(4, self.replace_base_macro(tmp)\
                                    .replace("${node_name}", node.name_)\
                                    .replace("${class_name}", node.class_name_)\
                                    .replace("${value_interface_type}", 'Input')\
                                    .replace("${value_name}", node.inputs_[i][0])\
                                    .replace("${value_type}", value_type)\
                                    .replace("${value_index}", str(i)))
        elif "${node_and_context}" in code:
            dedup_set = set()
            for n in global_nodes_order:
                node = global_nodes[n]
                if node.class_name_ in dedup_set:
                    continue
                dedup_set.add(node.class_name_)
                template = '''const ${class_name}* ${node_name}_node_ = nullptr;'''
                self.add_code(2, template.replace("${node_name}", node.name_)\
                              .replace("${class_name}", node.namespace_ + node.class_name_))
                template = '''dag_frame::NodeContext* ${node_name}_context_ = nullptr;'''
                self.add_code(2, template.replace("${node_name}", node.name_)\
                              .replace("${class_name}", node.namespace_ + node.class_name_))
        elif "${ut_func}" in code:
            dedup_set = set()
            for n in global_nodes_order:
                node = global_nodes[n]
                if self._is_pure_op_node(node):
                    continue
                if node.class_name_ in dedup_set:
                    continue
                dedup_set.add(node.class_name_)
                template = '''inline void Set${class_name}${value_interface_type}${value_name}(const ${value_type}& value) {
  return ${node_name}_context_->Set${value_interface_type}<${value_type}>(dag_tool::k${class_name}${value_interface_type}${value_name}, &value);
}
inline ${value_type}& ${class_name}${value_interface_type}${value_name}() {
  return *${node_name}_context_->Mutable${value_interface_type}<${value_type}>(dag_tool::k${class_name}${value_interface_type}${value_name});
}'''
                for i in xrange(len(node.inputs_)):
                    value_type = node.inputs_[i][1]
                    if value_type.startswith('const '):
                        value_type = value_type[6:]
                    for tmp in template.split('\n'):
                        self.add_code(2, self.replace_base_macro(tmp)\
                                .replace("${node_name}", node.name_)\
                                .replace("${class_name}", node.class_name_)\
                                .replace("${value_interface_type}", 'Input')\
                                .replace("${value_name}", node.inputs_[i][0])\
                                .replace("${value_type}", value_type)\
                                .replace("${value_index}", str(i)))
                template = '''inline ${value_type}& ${class_name}${value_interface_type}${value_name}() {
  return *${node_name}_context_->Mutable${value_interface_type}<${value_type}>(dag_tool::k${class_name}${value_interface_type}${value_name});
}'''
                for i in xrange(len(node.outputs_)):
                    value_type = node.outputs_[i][1]
                    if value_type.startswith('const '):
                        value_type = value_type[6:]
                    for tmp in template.split('\n'):
                        self.add_code(2, self.replace_base_macro(tmp)\
                                .replace("${node_name}", node.name_)\
                                .replace("${class_name}", node.class_name_)\
                                .replace("${value_interface_type}", 'Output')\
                                .replace("${value_name}", node.outputs_[i][0])\
                                .replace("${value_type}", value_type)\
                                .replace("${value_index}", str(i)))
        else:
            self.add_code(0, code)
        return True

    def dump(self, codes, path):
        """将代码打印到文件
        Args:
            codes: 需要输出的代码内容
            path: 输出代码的目标路径
        """
        f = open(path, 'w')
        f.write("// Generated by the dag_frame.py.  DO NOT EDIT!\n")
        f.write("// source: " + sys.argv[0] + '\n')
        for line in codes:
            if len(line) > 110 or '>>' in line:
                f.write(line + "  // NOLINT\n")
            else:
                f.write(line + "\n")
        print "Generated graph code : " + path

    def create_ut(self):
        """生成 ut 源代码"""
        self.code_ = list()
        for line in UTHeaderTemplate().split('\n'):
            self.replace_macro(line)
        self.dump(self.code_, self.ut_path_ + '.h')

    def create_cc(self):
        """生成c++源代码"""
        self.code_ = list()
        for line in SourceTemplate().split('\n'):
            self.replace_macro(line)
        self.dump(self.code_, self.path_ + '.cc')

    def create_h(self):
        """生成c++头文件代码"""
        self.code_ = list()
        for line in HeaderTemplate().split('\n'):
            self.replace_macro(line)
        self.dump(self.code_, self.path_ + '.h')

    def create_schema(self):
        f = open(self.schema_path_, 'w')
        f.write(global_dag_schema.__str__())
        print "Generated dag schema: " + self.schema_path_

    def create_dot(self):
        """
        将图结构输出为dot格式，包括条件图
        """
        if draw_graph_names is None or len(draw_graph_names) == 0 :
            return
        # 画出所有graph
        if len(draw_graph_names) == 1 and draw_graph_names[0].lower() == "all":
            for svc_interface, graph in global_service_to_graph.items():
                self.draw_dot_graph(graph, svc_interface, edge_info)
            return

        # 画出指定graph
        for svc_interface in draw_graph_names:
            if svc_interface not in global_service_to_graph:
                print "DAG {} Plot Failed, Wrong [service::interface] name ".format(svc_interface)
                continue
            graph = global_service_to_graph[svc_interface]
            self.draw_dot_graph(graph, svc_interface, edge_info)


    def to_dot_def_nodes(self,nodes,file):
        """输出所有节点的dot定义
        Args:
            nodes (list): 节点列表
            file : 输出文件
        """
        for node_name in nodes:
            file.write('"{}" [label="{}"];\n'.format(node_name, node_name))

    def draw_dot_graph(self,graph, svc_interface, show_edge_info):
        """将图结构输出为dot格式,包括该图的条件图
        Args:
            graph: 要输出的图对象
            svc_interface: 图名(service::interface)
            show_edge_info: 是否显示边信息
        """
        graph_name = svc_interface.replace("::/","_").replace("::","_").replace("/","_").rstrip('_')
        dir = os.path.dirname(self.path_)
        filename = os.path.join(dir, graph_name + '.dot')
        colors=["lightblue","lightcyan","lightyellow","lightgreen","lightpink","lightgrey","lightcoral"]

        with open(filename, 'w') as f:
            f.write('digraph G {\nlabelloc=t;\n')

            # 设置DAG的标签
            f.write('label="{}";\n'.format(graph_name))

            # 添加虚拟开始节点
            f.write('"start" [shape=Mdiamond, label="start"];\n')
            start_nodess = []

            # 处理主流程图
            # 主流程框
            f.write('subgraph cluster_main_flow  {\nlabel=\"main_flow\";\ncolor=pink;\nstyle=filled;\nfontcolor="blue";\n')
            # 输出主图节点
            self.to_dot_def_nodes(graph.nodes_,f)
            # 输出主图边
            for i, edge in enumerate(graph.graph_edges_):
                parts = edge.split(':')
                named_edge = graph.named_edges_[i]
                if len(parts) == 1:
                    start_node_name = parts[0]
                    label = "else" if len(graph.condition_graph_)>0 else ""
                    start_nodess.append((start_node_name, label))
                else:
                    if show_edge_info:
                        f.write('"{}" -> "{}" [label="{} -> {}" lp="e"];\n'.format(parts[0], parts[2], named_edge[0], named_edge[1]))
                    else:
                        f.write('"{}" -> "{}" [label="{} -> {}"];\n'.format(parts[0], parts[2], parts[1], parts[3]))

            f.write('}\n')

            # 处理条件图
            for i, condition_graph in enumerate(graph.condition_graph_):
                condition_indictator = 'condition_{}'.format(i)
                condition_name = 'FLAGS_{}'.format(condition_graph.condition_)
                color_id = i%len(colors)
                f.write('subgraph cluster_{}  {{\nlabel="{}";\ncolor={};\nstyle=filled;\nfontcolor="blue";\n'.format(condition_indictator,condition_name,colors[color_id]))

                for node_name in condition_graph.nodes_:
                    f.write('"{}_{}" [label="{}"];\n'.format(node_name, i, node_name))
                for j , edge in enumerate(condition_graph.graph_edges_):
                    parts = edge.split(':')
                    named_edge = condition_graph.named_edges_[j]
                    if len(parts) == 1:
                        start_nodess.append(("{}_{}".format(parts[0],i), condition_name))
                    else:
                        if show_edge_info:
                            f.write('"{}_{}" -> "{}_{}" [label="{} -> {}" lp="e"];\n'.format(parts[0], i, parts[2], i, named_edge[0], named_edge[1]))
                        else:
                            f.write('"{}_{}" -> "{}_{}" [label="{} -> {}"];\n'.format(parts[0], i, parts[2], i, parts[1], parts[3]))

                f.write('}\n')

            for start_edge in start_nodess:
                f.write('"start" -> "{}" [style="dashed" label="{}" fontcolor="green"];\n'.format(start_edge[0], start_edge[1]))

            f.write('}\n')

        print "Generated graph diagram: " + filename
