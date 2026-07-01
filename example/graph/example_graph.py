#!/bin/python
# -*- coding: utf-8 -*

# import dag_frame 代码生成工具
import sys
sys.path.append('tools')
import dag_frame as df

# 构建图生成器
g = df.GraphCreater('Example', 'dag_frame.example', 'example/graph', 'graph_num=10', 10)
g.set_node_path('example/node')
# 创建 rpc service
g.create_rpc('ExampleService', 'example/api/example_service.proto', True)
# 图中安装 exp var 实验变量组建
g.install_exp_var('example/component/exp_vars_example.h')
# 图中安装 trace 组建
g.install_tracker('example/component/tracker_example.h', 'DagTracker')
# 图中安装日志组建
g.install_logger('example/component/example_log.proto', 'ExampleLog')

# 注册 node , 声明输入、输出、属性
a = df.Node("ANode", "a")\
        .Output("A", "int")\
        .Attr("FlagA", True)
b = df.Node("EndNode", "b")\
        .Input("A", "int")\
        .Attr("FlagA", 8)
c = df.Node("ExampleAsyncNode", "c")\
        .Input("A", "int")\
        .Output("B", "int")\
        .Attr("FlagA", 1.2)
d = df.Node("ExampleNode", "d")\
        .Input("A", "int")\
        .Output("B", "int")\
        .Attr("FlagA", 1.2)
f = df.Node("FNode", "f")\
        .Input("A", "int", True)\
        .Input("B", "int", True)\
        .Attr("FlagA", "hello")
f2 = df.Node("FNode", "f2")\
        .Input("A", "int", True)\
        .Input("B", "int", True)\
        .Attr("FlagA", "hello")
f2.Op("ExampleOp1")

op_a = df.Node("Node", "op_a")\
        .Input("A", "int", True)\
        .Input("B", "int", True)

op_a \
    .If("EXP_VAR_258_enable_exp==true") \
        .If("(slot_id==51 and bucket_id==1 and platform==1) or (slot_id in 52,53 and bucket_id==1)") \
            .Op("ExampleOp1") \
        .ElseIf("slot_id==51 and bucket_id==2") \
            .Op("ExampleOp2") \
        .Else() \
            .Op("ExampleOp3") \
        .End() \
    .End() \
    .If("(EXP_VAR_258_enable_exp!=false and EXP_VAR_258_int_exp==1) or (slot_id==52 and EXP_VAR_258_int_exp==2)") \
        .If("(slot_id==51 and bucket_id==1) or (slot_id==52 and bucket_id==2)") \
            .Op("ExampleOp4") \
        .ElseIf("slot_id<=52 and bucket_id<3") \
            .Op("ExampleOp5") \
        .Else() \
            .Op("ExampleOp6") \
        .End() \
    .End() \
    .Op("ExampleOp7")\
    .Op("ExampleOp8")\
    .If("not (slot_id==30 and bucket_id==2)") \
        .Op("ExampleOp9")\
    .End() \
    .If("loop_time_cut_test == false and ((slot_id==51 and bucket_id>=1) or (slot_id==52 and bucket_id>0))") \
        .For(df.RankList, "RankListTestVar", "TestVar")\
            .Op("ExampleOp10") \
        .End()\
        .For(df.StdVector, "StdVectorTestVar", "TestVar")\
            .Op("ExampleOp10") \
        .End()\
    .ElseIf("loop_time_cut_test == true") \
        .For(df.RankList, "RankListTestVar", "TestVar")\
            .Op("ExampleOp10") \
        .End()\
        .For(df.StdVector, "StdVectorTestVar", "TestVar")\
            .Op("ExampleOp10") \
        .End()\
    .ElseIf("not (slot_id==51 and bucket_id==2)") \
        .Op("ExampleOp11") \
    .Else() \
        .Op("ExampleOp12") \
    .End()\
    .Op("InitFailedOp")\
    .Op("RegistrationRuleFailedOp")\
    .Op("ExampleOp13")\
    .Op("FailedOp")\
    .Op("ExampleOp14")

common_sub_graph = g.create_sub_graph()
c_res = common_sub_graph.add_node(c)
d_res = common_sub_graph.add_node(d, c_res[0])

# 创意一个子图，并向图中添加 node
# 将子图绑定到ExampleService的Interface接口
s_g0 = g.create_graph().bind('ExampleService', 'Interface').bind('ExampleService', 'Interface2')
a_res = s_g0.add_node(a)
b_res = s_g0.add_node(b, a_res[0])
# 创建一个有条件的子图
# 只会执行满足条件的子图
s_g0_1 = s_g0.create_condition_graph().add_condition('condition')
a_res = s_g0_1.add_node(a)
c_res = s_g0_1.add_node(c, a_res[0])
d_res = s_g0_1.add_node(d, a_res[0])
f_res = s_g0_1.add_node(f, c_res[0], d_res[0])
s_g0_2 = s_g0.create_condition_graph().add_condition('condition2')
a_res = s_g0_2.add_node(a)
b_res = s_g0_2.add_node(b, a_res[0])

# 生成图的 c++ 代码
g.create()
