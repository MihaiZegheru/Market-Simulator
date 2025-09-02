import os
import re

def find_todos_in_file(file_path):
    """Search for TODOs in a single file."""
    todos = []
    with open(file_path, 'r', encoding='utf-8', errors='ignore') as file:
        for line_number, line in enumerate(file, start=1):
            match = re.search(r'// TODO\(b/(\d+)\):\s*(.+)', line)  # Extract number and task text
            if match:
                todo_number = int(match.group(1))
                task_text = match.group(2).strip()
                todos.append((todo_number, line_number, task_text))
    return todos

def scan_project_for_todos(directory):
    """Recursively scan the project directory for TODOs."""
    todo_list = []
    for root, _, files in os.walk(directory):
        for file in files:
            file_path = os.path.join(root, file)
            todos = find_todos_in_file(file_path)
            if todos:
                todo_list.append((file_path, todos))
    return todo_list

def generate_todo_report(todo_list):
    """Generate a report of all TODOs found, sorted by the TODO number."""
    print("TODOs Found (Sorted by TODO Number):")
    sorted_todos = []

    for file_path, todos in todo_list:
        for todo in todos:
            todo_number, line_number, todo_text = todo
            sorted_todos.append((todo_number, file_path, line_number, todo_text))
    sorted_todos.sort(key=lambda x: x[0])

    padding = 0
    for todo_number, file_path, line_number, todo_text in sorted_todos:
        entry_length = len(f"TODO(b/{todo_number}) in {file_path} at line {line_number}: ")
        if entry_length > padding:
            padding = entry_length

    for todo_number, file_path, line_number, todo_text in sorted_todos:
        print(f"TODO(b/{todo_number}) in {file_path} at line {line_number}:".ljust(padding) + f"{todo_text}")

if __name__ == "__main__":
    project_directory = "../"
    todo_list = scan_project_for_todos(project_directory)
    generate_todo_report(todo_list)