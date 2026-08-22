#!/usr/bin/env python
#
# framework_headers.py:jeff
#
# Options implemented:
#
# --revert
#

import os
import re
import sys

# Set target directory where your C++ source/header files are located
DIRECTORY = "."
AUDIT_LOG_FILE = "framework_headers.log"

# Complete list of modules based on your directory layout
MODULES = [
    "actions",
    "audio",
    "core",
    "graphics",
    "gui",
    "math",
    "ptree",
    "serializers",
    "system",
]

MODULES_GROUP = "|".join(MODULES)

# Target include regex patterns
DEEP_PATTERN = re.compile(rf'#include\s+([<"])nomlib/({MODULES_GROUP})/(.+?)([>"])')
ROOT_PATTERN = re.compile(rf'#include\s+([<"])nomlib/({MODULES_GROUP})\.(hpp|h)([>"])')

def remove_comments(source_code):
    """Temporary strip comments to safely evaluate clean code structure."""
    pattern = r'//.*?$|/\*.*?\*/'
    return re.sub(pattern, '', source_code, flags=re.MULTILINE | re.DOTALL)

def update_includes(file_path):
    with open(file_path, 'r', encoding='utf-8', errors='ignore') as f:
        content = f.read()

    # Locate comment positions to avoid modifying them
    comment_mask = []
    comment_pattern = re.compile(r'//.*?$|/\*.*?\*/', re.MULTILINE | re.DOTALL)
    for match in comment_pattern.finditer(content):
        comment_mask.append((match.start(), match.end()))

    lines = content.splitlines(keepends=True)
    modified_lines = []
    file_log_entries = []
    current_char_idx = 0
    file_updated = False

    for line_num, line in enumerate(lines, 1):
        new_line = line
        line_len = len(line)

        # Determine if this line falls inside a known comment block
        is_comment = any(start <= current_char_idx < end for start, end in comment_mask)

        if not is_comment and not line.strip().startswith("//") and not line.strip().startswith("/*"):
            if DEEP_PATTERN.search(new_line):
                new_line = DEEP_PATTERN.sub(r'#include \1nomlib-\2/\3\4', new_line)
            if ROOT_PATTERN.search(new_line):
                new_line = ROOT_PATTERN.sub(r'#include \1nomlib-\2.\3\4', new_line)

        if new_line != line:
            file_updated = True
            file_log_entries.append(
                f"Line {line_num}:\n"
                f"  [-] {line.strip()}\n"
                f"  [+] {new_line.strip()}\n"
            )

        modified_lines.append(new_line)
        current_char_idx += line_len

    if file_updated:
        with open(file_path, 'w', encoding='utf-8') as f:
            f.writelines(modified_lines)
        return file_log_entries

    return []

def run_transform():
    """Runs the code search and replace step while saving an audit log."""
    audit_log_data = []
    total_files_updated = 0

    for root, _, files in os.walk(DIRECTORY):
        for file in files:
            if file.endswith(('.cpp', '.hpp', '.h', '.cc', '.cxx')):
                file_path = os.path.join(root, file)
                log_entries = update_includes(file_path)

                if log_entries:
                    total_files_updated += 1
                    audit_log_data.append(f"=== File: {file_path} ===\n")
                    audit_log_data.extend(log_entries)
                    audit_log_data.append("\n")

    with open(AUDIT_LOG_FILE, 'w', encoding='utf-8') as log_f:
        log_f.write(f"--- HEADER TRANSFORMATION AUDIT LOG ---\n")
        log_f.write(f"Total files updated: {total_files_updated}\n\n")
        if audit_log_data:
            log_f.writelines(audit_log_data)
        else:
            log_f.write("No matching header includes found. Codebase is clean.\n")

    print(f"Update complete! {total_files_updated} files modified.")
    print(f"Detailed change summary saved to: {AUDIT_LOG_FILE}")

def run_revert():
    """Parses the generated audit log file and performs an exact rollback."""
    if not os.path.exists(AUDIT_LOG_FILE):
        print(f"Error: Audit log file '{AUDIT_LOG_FILE}' not found. Cannot revert.")
        return

    with open(AUDIT_LOG_FILE, 'r', encoding='utf-8') as f:
        log_content = f.read()

    # Parse out files and changes from the log
    file_sections = log_content.split("=== File: ")
    revert_count = 0

    for section in file_sections[1:]:
        lines = section.splitlines()
        file_path = lines[0].split(" ===")[0].strip()

        if not os.path.exists(file_path):
            print(f"Warning: File {file_path} missing. Skipping rollback for this file.")
            continue

        with open(file_path, 'r', encoding='utf-8') as f:
            file_lines = f.readlines()

        # Iterate backward through the changes to safely update lines without offsetting index mappings
        changes = []
        curr_line_num = None
        curr_old_val = None

        for log_line in lines[1:]:
            if log_line.startswith("Line "):
                curr_line_num = int(log_line.split()[1].replace(":", ""))
            elif log_line.startswith("  [-] "):
                curr_old_val = log_line[6:]  # Extract the text after '[-] '

            if curr_line_num is not None and curr_old_val is not None:
                changes.append((curr_line_num, curr_old_val))
                curr_line_num = None
                curr_old_val = None

        # Apply reversions bottom-up
        changes.sort(key=lambda x: x[0], reverse=True)
        for line_idx, old_text in changes:
            # Preserve the original endlines present in the destination file
            ending = "\n" if file_lines[line_idx - 1].endswith("\n") else ""
            file_lines[line_idx - 1] = old_text + ending

        with open(file_path, 'w', encoding='utf-8') as f:
            f.writelines(file_lines)

        print(f"Successfully reverted changes in: {file_path}")
        revert_count += 1

    print(f"\nRollback complete. Restored {revert_count} files to original states.")

if __name__ == '__main__':
    if len(sys.argv) > 1 and sys.argv[1] == '--revert':
        print("Initiating rollback procedure...")
        run_revert()
    else:
        print("Running transformation script...")
        run_transform()

