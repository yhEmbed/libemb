#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
验证README.md文档是否包含所有头文件中的结构体、枚举和函数
"""

import os
import re


def parse_header_file(file_path):
    """
    解析头文件，提取结构体和函数信息
    :param file_path: 头文件路径
    :return: 包含结构体和函数信息的字典
    """
    with open(file_path, 'r') as f:
        content = f.read()
    
    result = {
        'enums': [],
        'structs': [],
        'functions': []
    }
    
    # 解析枚举类型
    enum_pattern = r'/\*!\s*\\enum\s+(\w+)\s*\\brief\s+(.*?)\*/\s*typedef\s+enum\s*\{([^}]*)\}\s+\1;'
    enums = re.findall(enum_pattern, content, re.DOTALL)
    for enum_name, enum_desc, enum_members in enums:
        enum_info = {
            'name': enum_name,
            'desc': enum_desc.strip() if enum_desc.strip() else "",
            'members': []
        }
        
        # 提取枚举成员
        member_pattern = r'(\w+)\s*(?:=\s*([^,}\s]+))?\s*,?\s*(?:/\*!<\s*(.*?)\s*\*/)?'
        members = re.findall(member_pattern, enum_members)
        current_value = 0
        
        for member_name, member_value, member_desc in members:
            if member_value:
                try:
                    # 处理十六进制值
                    if member_value.startswith('0x') or member_value.startswith('0X'):
                        current_value = int(member_value, 16)
                    else:
                        current_value = int(member_value)
                except ValueError:
                    # 如果无法转换为整数，保持当前值
                    pass
            
            enum_info['members'].append({
                'name': member_name,
                'value': str(current_value),
                'desc': member_desc.strip() if member_desc else ""
            })
            
            current_value += 1
        
        result['enums'].append(enum_info)
    
    # 解析结构体
    struct_pattern = r'/\*!\s*\\struct\s+(\w+)\s*\\brief\s+(.*?)\*/\s*typedef\s+struct\s*\{([^}]*)\}\s+\1;'
    structs = re.findall(struct_pattern, content, re.DOTALL)
    for struct_name, struct_desc, struct_members in structs:
        struct_info = {
            'name': struct_name,
            'desc': struct_desc.strip() if struct_desc.strip() else "",
            'members': []
        }
        
        # 提取结构体成员
        member_pattern = r'(\w+)\s+(\*?\w+)\s*;\s*(?:/\*!<\s*(.*?)\s*\*/)?'
        members = re.findall(member_pattern, struct_members)
        for member_type, member_name, member_desc in members:
            struct_info['members'].append({
                'type': member_type.strip(),
                'name': member_name.strip(),
                'desc': member_desc.strip() if member_desc else ""
            })
        
        result['structs'].append(struct_info)
    
    # 解析函数 - 使用更简单的方法
    lines = content.split('\n')
    i = 0
    
    while i < len(lines):
        original_line = lines[i]
        line = original_line.strip()
        
        # 检查是否是Doxygen函数注释（使用正则匹配，支持行首空格）
        if re.match(r'^\s*/\*!', original_line):
            # 收集完整的注释块
            func_comment = original_line
            i += 1
            while i < len(lines) and '*/' not in lines[i]:
                func_comment += '\n' + lines[i]
                i += 1
            if i < len(lines):
                func_comment += '\n' + lines[i]
                i += 1
            
            # 查找函数定义（跳过空行和注释行）
            while i < len(lines) and (lines[i].strip() == '' or lines[i].strip().startswith('#')):
                i += 1
            
            if i < len(lines):
                func_def_line = lines[i]
                i += 1  # 增加i，避免无限循环
                
                # 处理所有函数
                # 简单匹配：函数名后面跟着左括号
                func_name_match = re.search(r'(\w+)\s*\(', func_def_line)
                if func_name_match:
                    func_name = func_name_match.group(1)
                    
                    # 提取返回类型（左括号前面的部分）
                    func_return_type = func_def_line.split(func_name)[0].strip()
                    
                    # 提取参数列表（括号内的部分）
                    params_match = re.search(r'\((.*?)\)', func_def_line)
                    func_params = params_match.group(1) if params_match else ''
                    
                    func_info = {
                        'name': func_name,
                        'return_type': func_return_type,
                        'params': [],
                        'desc': "",
                        'retval_desc': ""
                    }
                    
                    # 提取函数描述
                    desc_match = re.search(r'\\brief\s+(.*?)(?=\\param|\\retval|\*/)', func_comment, re.DOTALL)
                    if desc_match:
                        func_info['desc'] = desc_match.group(1).strip()
                    
                    # 提取返回值描述
                    retval_match = re.search(r'\\retval\s+(.*?)(?=\\param|\\note|\*/)', func_comment, re.DOTALL)
                    if retval_match:
                        retval_desc = retval_match.group(1).strip()
                        if retval_desc.endswith(' *'):
                            retval_desc = retval_desc[:-2].strip()
                        func_info['retval_desc'] = retval_desc
                    
                    # 提取参数信息
                    param_pattern = r'\\param\[(in|out|inout)\]\s+(\w+)\s*:\s+(.*?)(?=\\param|\\retval|\*/)'
                    params = re.findall(param_pattern, func_comment, re.DOTALL)
                    
                    # 从函数原型中提取参数类型
                    param_types = {}
                    if func_params.strip() != "void":
                        # 更智能的参数解析：处理const和指针
                        param_list = []
                        current_param = ''
                        level = 0
                        
                        for char in func_params:
                            if char == '(':
                                level += 1
                            elif char == ')':
                                level -= 1
                            elif char == ',' and level == 0:
                                param_list.append(current_param.strip())
                                current_param = ''
                                continue
                            current_param += char
                        
                        if current_param.strip():
                            param_list.append(current_param.strip())
                        
                        for param in param_list:
                            # 寻找参数名（最后一个单词，可能前面有指针符号）
                            param_parts = []
                            j = 0
                            param_len = len(param)
                            
                            while j < param_len:
                                if param[j] == '*' or param[j] == '&':
                                    # 处理指针和引用符号
                                    ptr_part = ''
                                    while j < param_len and (param[j] == '*' or param[j] == '&'):
                                        ptr_part += param[j]
                                        j += 1
                                    param_parts.append(ptr_part)
                                elif param[j].isspace():
                                    j += 1
                                else:
                                    # 处理普通单词
                                    word_part = ''
                                    while j < param_len and not param[j].isspace():
                                        word_part += param[j]
                                        j += 1
                                    param_parts.append(word_part)
                            
                            if param_parts:
                                # 参数名是最后一个非指针/引用的部分
                                for j in range(len(param_parts)-1, -1, -1):
                                    if not (param_parts[j].startswith('*') or param_parts[j].startswith('&')):
                                        param_name = param_parts[j]
                                        # 类型是前面所有部分
                                        param_type = ' '.join(param_parts[:j])
                                        break
                                else:
                                    param_name = param_parts[-1]
                                    param_type = ' '.join(param_parts[:-1])
                                
                                param_types[param_name] = param_type
                    
                    # 合并参数信息
                    if params:
                        for param_dir, param_name, param_desc in params:
                            func_info['params'].append({
                                'name': param_name.strip(),
                                'type': param_types.get(param_name.strip(), ''),
                                'desc': param_desc.strip(),
                                'direction': param_dir.strip()
                            })
                    elif param_types:
                        for param_name, param_type in param_types.items():
                            func_info['params'].append({
                                'name': param_name,
                                'type': param_type,
                                'desc': "",
                                'direction': ""
                            })
                    
                    result['functions'].append(func_info)
                
                i += 1
        else:
            # 如果不是注释行，增加i
            i += 1
    
    return result


def read_readme_content(readme_path):
    """
    读取README.md文件内容
    :param readme_path: README.md文件路径
    :return: README.md文件内容
    """
    with open(readme_path, 'r') as f:
        return f.read()


def validate_documentation(header_files_info, readme_content):
    """
    验证文档完整性
    :param header_files_info: 头文件信息字典
    :param readme_content: README.md文件内容
    :return: 缺失的内容列表
    """
    missing_items = []
    
    # 验证每个头文件的内容
    for filename, info in header_files_info.items():
        # 验证枚举类型
        for enum in info['enums']:
            if enum['name'] not in readme_content:
                missing_items.append(f"枚举类型 '{enum['name']}' 在文件 '{filename}' 中缺失")
            
            # 验证枚举成员
            for member in enum['members']:
                if member['name'] not in readme_content:
                    missing_items.append(f"枚举成员 '{member['name']}' 在文件 '{filename}' 的枚举 '{enum['name']}' 中缺失")
        
        # 验证结构体
        for struct in info['structs']:
            if struct['name'] not in readme_content:
                missing_items.append(f"结构体 '{struct['name']}' 在文件 '{filename}' 中缺失")
            
            # 验证结构体成员
            for member in struct['members']:
                if member['name'] not in readme_content:
                    missing_items.append(f"结构体成员 '{member['name']}' 在文件 '{filename}' 的结构体 '{struct['name']}' 中缺失")
        
        # 验证函数
        for func in info['functions']:
            if func['name'] not in readme_content:
                missing_items.append(f"函数 '{func['name']}' 在文件 '{filename}' 中缺失")
    
    return missing_items


def main():
    """
    主函数
    """
    # 项目根目录（tools目录的父目录）
    root_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    
    # 遍历inc目录下的所有头文件
    inc_dir = os.path.join(root_dir, 'inc')
    header_files_info = {}
    
    for root, dirs, files in os.walk(inc_dir):
        for file in files:
            if file.endswith('.h'):
                # 获取文件名（包含相对路径，不包含扩展名）
                rel_path = os.path.relpath(root, inc_dir)
                rel_file_path = os.path.join(rel_path, file)
                filename = os.path.splitext(rel_file_path)[0]
                file_path = os.path.join(root, file)
                
                # 解析头文件
                header_files_info[filename] = parse_header_file(file_path)
    
    # 读取README.md文件
    readme_path = os.path.join(root_dir, 'README.md')
    if not os.path.exists(readme_path):
        print("错误：README.md文件不存在！")
        return
    
    readme_content = read_readme_content(readme_path)
    
    # 验证文档完整性
    missing_items = validate_documentation(header_files_info, readme_content)
    
    # 输出结果
    if missing_items:
        print("发现以下内容缺失：")
        for item in missing_items:
            print(f"  - {item}")
        print(f"\n总共有 {len(missing_items)} 个缺失项")
    else:
        print("文档验证通过！所有头文件中的结构体、枚举和函数都已生成到README.md中。")


if __name__ == '__main__':
    main()