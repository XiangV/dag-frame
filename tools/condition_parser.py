#!/bin/python
# -*- coding: utf-8 -*

import re

def process_tokens(tokens):
    result = []
    i = 0
    while i < len(tokens):
        token = tokens[i]
        if token == 'in':
            # 收集 `in` 后的逗号分隔列表
            start = i + 1
            while tokens[start] == '':
                start += 1

            j = start
            while j < len(tokens):
                next_token = tokens[j + 1]
                if next_token != ',':
                    break
                j += 2
            end = j + 1
            # 合并列表中的逗号和变量名
            elements = tokens[start:end]
            merged = ''.join(elements)
            result.append('in')
            result.append(merged)
            i = end
        else:
            result.append(token)
            i += 1
    return result

class Tokenizer:
    def __init__(self, s):
        """
        将条件字符串分解为标记（Token），例如:
        "slot_id == 51 and bucket_id == 1" → ["slot_id", "==", "51", "and", ...]
        """
        # 正则表达式匹配所有合法标记：
        # - 逻辑运算符：and, or, not
        # - 比较运算符：==, !=, <=, >=, <, >
        # - 标识符（变量名/数字）：\w+ 或 \d+
        # - 括号：( )
        #self.tokens = re.findall(r'\b(and|or|not|==|!=|<=|>=|<|>|\w+|[()]|\d+)', s)
        #self.tokens = re.findall(r'\b(and|or|not|==|!=|<=|>=|<|>|\w+|\(|\)|\d+)', s)
        pattern = r'(\d+(?:\.\d+)?|and|or|not|in|==|!=|<=|>=|<|>|\w+|\(|\)|,)'
        #pattern = r'($|$$|and|or|not|in|==|!=|<=|>=|<|>|\d+(?:\.\d+)?|[a-zA-Z_]\w*|,)'
        self.tokens = process_tokens(re.findall(pattern, s))
        self.pos = 0  # 当前解析位置

    def next(self):
        """获取下一个标记，并移动指针"""
        if self.pos < len(self.tokens):
            token = self.tokens[self.pos]
            self.pos += 1
            return token
        return None  # 没有更多标记

class Parser:
    def __init__(self, tokens):
        """
        递归下降解析器，将标记序列转换为抽象语法树（AST）。
        支持逻辑运算符（and/or/not）和比较运算符（==/</>/etc.）。
        """
        self.tokens = tokens
        self.current = tokens.next()  # 当前标记

    def parse(self):
        """入口方法：解析整个表达式"""
        return self.parse_expr()

    def parse_expr(self):
        """
        解析逻辑表达式（处理 and/or 运算符）。
        例如：(A and B) or C
        """
        left = self.parse_term()
        while self.current in ('and', 'or'):
            op = self.current
            self.current = self.tokens.next()
            right = self.parse_term()
            left = (op, left, right)  # 构造 AST 节点
            #print('expr')
            #print(left)
            #print(self.current)
        return left

    def parse_term(self):
        """
        解析比较表达式（处理 ==/</>/etc. 运算符）。
        例如：A == B or A > 10
        """
        left = self.parse_factor()
        while self.current in ('==', '!=', '<', '>', '<=', '>=', 'in'):
            op = self.current
            self.current = self.tokens.next()
            right = self.parse_factor()
            left = (op, left, right)  # 构造 AST 节点
            #print('term')
            #print(left)
        return left

    def parse_factor(self):
        """
        解析原子表达式（处理括号和 not 运算符）。
        例如：not (A == B) or (A and B)
        """
        token = self.current
        #print(token)
        if token == '(':
            self.current = self.tokens.next()
            expr = self.parse_expr()
            if self.current != ')':
                raise SyntaxError("Expected ')'")
            self.current = self.tokens.next()
            return expr
        elif token == 'not':
            self.current = self.tokens.next()
            expr = self.parse_factor()
            return ('not', expr)  # 构造 AST 节点
        else:
            self.current = self.tokens.next()
            return token  # 变量名或数字

def parse_condition(condition_str):
    #print(condition_str)
    tokenizer = Tokenizer(condition_str)
    #print(tokenizer.tokens)
    parser = Parser(tokenizer)
    ast = parser.parse()
    #print(ast)
    return ast

#parse_condition("(slot_id==1 and bucket_id==2) or (slot_id==3 and bucket_id==4)")
#parse_condition("(slot_id2==1.1 and bucket_id==a or not (slot_id==3 and bucket_id==4)) or (slot_id==5 and bucket_id==6)")
#parse_condition("(slot_id2==1.1 and bucket_id in a,b,c or not (slot_id==3 and bucket_id==4)) or (slot_id==5 and bucket_id==6)")
#print(True and False or True and False and True or True)
