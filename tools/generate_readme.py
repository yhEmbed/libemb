#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
自动生成libemb API文档
"""

import os
import re
import sys


def extract_version(cmake_file):
    """
    从CMakeLists.txt文件中提取版本号
    :param cmake_file: CMakeLists.txt文件路径
    :return: 版本号字符串
    """
    with open(cmake_file, 'r') as f:
        content = f.read()
    
    version_match = re.search(r'project\(libemb VERSION (\d+\.\d+\.\d+)', content)
    if version_match:
        return version_match.group(1)
    return "1.0.0"  # 默认版本号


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
        'functions': [],
        'file_info': {
            'name': '',
            'brief': '',
            'author': '',
            'copyright': '',
            'notes': []
        }
    }
    
    # 解析文件级Doxygen注释
    file_pattern = r'\/\*!\s*\\file\s+(\w+\.h)\s*(?:\\brief\s+(.*?))?\s*(?:\\author\s+(.*?))?\s*(?:\\copyright\s+(.*?))?\s*((?:\\note\s+.*?)*)\s*\*/'
    file_match = re.search(file_pattern, content, re.DOTALL)
    
    if file_match:
        result['file_info']['name'] = file_match.group(1) if file_match.group(1) else ''
        result['file_info']['brief'] = file_match.group(2) if file_match.group(2) else ''
        result['file_info']['author'] = file_match.group(3) if file_match.group(3) else ''
        result['file_info']['copyright'] = file_match.group(4) if file_match.group(4) else ''
        
        # 提取note标签内容（修订日志）
        notes = file_match.group(5)
        if notes:
            # 处理单个\note标签后的多行内容
            note_pattern = r'\\note\s+(.*?)(?=\\note|$)'
            note_matches = re.findall(note_pattern, notes, re.DOTALL)
            
            # 清理并分割多行注释
            for match in note_matches:
                # 分割行并清理空行
                lines = [line.strip() for line in match.strip().split('\n') if line.strip()]
                result['file_info']['notes'].extend(lines)
    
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


def generate_md_doc(version, header_files_info):
    """
    生成Markdown格式的文档
    :param version: 版本号
    :param header_files_info: 头文件信息字典
    :return: Markdown文档内容
    """
    md_content = f"# libemb API 文档\n\n" \
                 f"**版本**: {version}\n\n" \
                 f"> 本文档由C头文件自动生成\n\n" \
                 f"## 目录\n\n"
    
    # 生成目录
    for filename, info in header_files_info.items():
        md_content += f"- [{filename}](#{filename})\n"
        if info['enums']:
            md_content += f"  - [枚举类型](#{filename}-枚举类型)\n"
        if info['structs']:
            md_content += f"  - [结构体](#{filename}-结构体)\n"
        if info['functions']:
            md_content += f"  - [函数](#{filename}-函数)\n"
    
    md_content += "\n"
    
    # 生成每个文件的详细内容
    for filename, info in header_files_info.items():
        md_content += f"## {filename}\n\n" \
                     f"**文件**: `./inc/{filename}.h`\n\n" \
                     f"---\n\n"
        
        # 生成文件信息表格
        file_info = info['file_info']
        if any(file_info.values()):
            md_content += f"### {filename} 文件信息\n\n"
            md_content += f"| 类型     | 内容                                                         |\n"
            md_content += f"| -------- | ------------------------------------------------------------ |\n"
            md_content += f"| 文件名   | {file_info['name']}                                          |\n"
            md_content += f"| 简介     | {file_info['brief']}                                         |\n"
            md_content += f"| 作者     | {file_info['author']}                                        |\n"
            md_content += f"| 版权     | {file_info['copyright']}                                     |\n"
            
            # 处理修订日志
            if file_info['notes']:
                revision_log = '<br/>'.join([note.strip() for note in file_info['notes']])
                md_content += f"| 修订日志 | {revision_log} |\n"
            
            md_content += f"\n"
    
        # 生成枚举类型
        if info['enums']:
            md_content += f"### {filename} 枚举类型\n\n"
            for enum in info['enums']:
                md_content += f"#### {enum['name']}\n\n"
                if enum['desc']:
                    md_content += f"**说明：**\n{enum['desc']}\n\n"
                
                md_content += "**成员：**\n\n"
                md_content += "| 枚举值 | 数值 | 说明 |\n"
                md_content += "|--------|------|------|\n"
                for member in enum['members']:
                    value_str = member['value'] if member['value'] else ""
                    desc_str = member['desc'] if member['desc'] else ""
                    md_content += f"| {member['name']} | {value_str} | {desc_str} |\n"
                md_content += "\n"
    
        # 生成结构体
        if info['structs']:
            md_content += f"### {filename} 结构体\n\n"
            for struct in info['structs']:
                md_content += f"#### {struct['name']}\n\n"
                if struct['desc']:
                    md_content += f"**说明：**\n{struct['desc']}\n\n"
                
                md_content += "**成员：**\n\n"
                md_content += "| 成员 | 类型 | 说明 |\n"
                md_content += "|------|------|------|\n"
                for member in struct['members']:
                    md_content += f"| {member['name']} | {member['type']} | {member['desc']} |\n"
                md_content += "\n"
    
        # 生成函数
        if info['functions']:
            md_content += f"### {filename} 函数\n\n"
            for func in info['functions']:
                md_content += f"#### {func['name']}\n\n"
                if func['desc']:
                    md_content += f"**说明**：\n{func['desc']}\n\n"
                
                # 生成函数原型
                if func['params'] and not all(p['type'] == 'void' for p in func['params']):
                    params_str = ", ".join([f"{p['type']} {p['name']}" for p in func['params']])
                else:
                    params_str = "void"
                
                md_content += f"**函数原型**:\n\n```c\n{func['return_type']} {func['name']}({params_str});\n```\n\n"
                
                # 生成参数表格
                if func['params'] and not all(p['type'] == 'void' for p in func['params']):
                    md_content += "**参数**:\n\n"
                    md_content += "| 参数名 | 类型 | 说明 |\n"
                    md_content += "|--------|------|------|\n"
                    for param in func['params']:
                        param_type = param.get('type', '')
                        param_name = param.get('name', '')
                        param_desc = param.get('desc', '')
                        md_content += f"| {param_name} | {param_type} | {param_desc} |\n"
                    md_content += "\n"
                
                # 生成返回值表格
                md_content += "**返回值**:\n\n"
                md_content += "| 类型 | 说明 |\n"
                md_content += "|------|------|\n"
                md_content += f"| {func['return_type']} | {func['retval_desc']} |\n\n"
    
        md_content += "---\n\n"
    
    return md_content


def main():
    """
    主函数
    """
    # 项目根目录（tools目录的父目录）
    root_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    
    # 提取版本号
    cmake_file = os.path.join(root_dir, 'CMakeLists.txt')
    version = extract_version(cmake_file)
    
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
    
    # 生成Markdown文档
    md_content = generate_md_doc(version, header_files_info)
    
    # 写入README.md文件
    readme_file = os.path.join(root_dir, 'README.md')
    with open(readme_file, 'w') as f:
        f.write(md_content)
    
    print(f"README.md文档生成成功！版本：{version}")


if __name__ == '__main__':
    main()