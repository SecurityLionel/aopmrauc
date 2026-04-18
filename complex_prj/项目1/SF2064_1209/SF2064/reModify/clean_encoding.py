#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
清理文件中的乱码注释和编码问题
"""

import os
import re
import sys

def clean_file_content(content):
    """
    清理文件内容中的乱码
    策略：
    1. 删除非ASCII字符（除非是中文字符）
    2. 修复常见的乱码模式
    3. 保留合法的中文字符
    """
    # 首先尝试解码常见的中文编码问题
    # 修复常见的乱码模式
    replacements = [
        # 修复常见的中文乱码
        (r'', '编译器标志'),
        (r'Ŀļ', '目标文件'),
        (r'ɿִļ', '生成可执行文件'),
        (r'ԴļĿļ', '编译源文件到目标文件'),
        (r'', '清理'),
        (r'ĬĿ꣺', '默认目标：'),
        (r'־', '标志'),
        # 修复其他可能的乱码
        (r'[^\x00-\x7F\x4e00-\x9fff]', ' '),  # 删除非ASCII且非中文字符
    ]
    
    cleaned = content
    for pattern, replacement in replacements:
        if isinstance(replacement, str):
            cleaned = re.sub(pattern, replacement, cleaned)
    
    return cleaned

def clean_file(filepath):
    """清理单个文件"""
    try:
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            content = f.read()
        
        # 检查是否需要清理
        if re.search(r'[^\x00-\x7F\x4e00-\x9fff\n\r\t]', content):
            print(f"清理文件: {filepath}")
            cleaned = clean_file_content(content)
            
            with open(filepath, 'w', encoding='utf-8') as f:
                f.write(cleaned)
            return True
        return False
    except Exception as e:
        print(f"处理文件 {filepath} 时出错: {e}")
        return False

def clean_directory(directory):
    """清理目录下的所有文件"""
    cleaned_count = 0
    for root, dirs, files in os.walk(directory):
        for file in files:
            if file.endswith(('.c', '.h', '.txt', '.sh', 'Makefile')):
                filepath = os.path.join(root, file)
                if clean_file(filepath):
                    cleaned_count += 1
    
    return cleaned_count

def main():
    if len(sys.argv) > 1:
        target = sys.argv[1]
    else:
        target = '.'  # 当前目录
    
    if os.path.isdir(target):
        print(f"开始清理目录: {target}")
        cleaned = clean_directory(target)
        print(f"完成清理，共处理 {cleaned} 个文件")
    elif os.path.isfile(target):
        print(f"开始清理文件: {target}")
        clean_file(target)
        print("文件清理完成")
    else:
        print(f"目标不存在: {target}")

if __name__ == '__main__':
    main()