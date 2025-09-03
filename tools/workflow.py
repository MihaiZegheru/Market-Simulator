import os
import re
import sqlite3
import argparse

DB_PATH = "../storage/tools/workflow_todos.db"

def find_todos_in_file(file_path):
    """Search for TODOs in a single file."""
    todos = []
    with open(file_path, 'r', encoding='utf-8', errors='ignore') as file:
        for line_number, line in enumerate(file, start=1):
            match = re.search(r'(?:#|//|/\*|\*/)\s*TODO\(b/(\d+)\):\s*(.+)', line)
            if match:
                todo_number = int(match.group(1))
                task_text = match.group(2).strip()
                todos.append((todo_number, file_path, line_number, task_text))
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
            todo_number, file_path, line_number, todo_text = todo
            sorted_todos.append((todo_number, file_path, line_number, todo_text))
    sorted_todos.sort(key=lambda x: x[0])

    padding = 0
    for todo_number, file_path, line_number, todo_text in sorted_todos:
        entry_length = len(f"TODO(b/{todo_number}) in {file_path} at line {line_number}: ")
        if entry_length > padding:
            padding = entry_length

    for todo_number, file_path, line_number, todo_text in sorted_todos:
        print(f"TODO(b/{todo_number}) in {file_path} at line {line_number}:".ljust(padding) + f"{todo_text}")

def initialize_database():
    """Initialize the SQLite database for storing TODOs."""
    conn = sqlite3.connect(DB_PATH)
    cursor = conn.cursor()
    cursor.execute("""
        CREATE TABLE IF NOT EXISTS todos (
            id INTEGER PRIMARY KEY,
            todo_number INTEGER UNIQUE,
            file_path TEXT,
            line_number INTEGER,
            todo_text TEXT,
            status TEXT
        )
    """)
    conn.commit()
    conn.close()

def save_todos_to_database(todo_list):
    """Save all found TODOs to the database."""
    conn = sqlite3.connect(DB_PATH)
    cursor = conn.cursor()

    for file_path, todos in todo_list:
        for todo in todos:
            todo_number, file_path, line_number, todo_text = todo
            cursor.execute("""
                SELECT status FROM todos WHERE todo_number = ?
            """, (todo_number,))
            existing_todo_status = cursor.fetchone()
            

            if existing_todo_status:
                if existing_todo_status == "fixed":
                    continue

                cursor.execute("""
                    UPDATE todos
                    SET file_path = ?, line_number = ?, todo_text = ?
                    WHERE todo_number = ?
                """, (file_path, line_number, todo_text, todo_number))
            else:
                cursor.execute("""
                    INSERT INTO todos (todo_number, file_path, line_number, todo_text, status)
                    VALUES (?, ?, ?, ?, ?)
                """, (todo_number, file_path, line_number, todo_text, "open"))

    conn.commit()
    conn.close()

def mark_todo_as_fixed(todo_number):
    """Mark a TODO as fixed in the database."""
    conn = sqlite3.connect(DB_PATH)
    cursor = conn.cursor()
    cursor.execute("""
        UPDATE todos
        SET status = 'fixed'
        WHERE todo_number = ?
    """, (todo_number,))
    if cursor.rowcount == 0:
        print(f"TODO(b/{todo_number}) not found in the database.")
    else:
        print(f"TODO(b/{todo_number}) marked as fixed.")
    conn.commit()
    conn.close()

def list_todos():
    """List all TODOs in the database."""
    conn = sqlite3.connect(DB_PATH)
    cursor = conn.cursor()
    cursor.execute("SELECT todo_number, file_path, line_number, todo_text, status FROM todos ORDER BY todo_number")
    rows = cursor.fetchall()

    padding = 0
    for todo_number, file_path, line_number, todo_text, _ in rows:
        entry_length = len(f"TODO(b/{todo_number}) in {file_path} at line {line_number}: ")
        if entry_length > padding:
            padding = entry_length

    for todo_number, file_path, line_number, todo_text, status in rows:
        if status == "fixed":
            continue
        print(f"TODO(b/{todo_number}) in {file_path} at line {line_number}:".ljust(padding) + f"{todo_text}")

    conn.close()

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Manage TODOs in the project.")
    subparsers = parser.add_subparsers(dest="command", required=True)

    # Gather command
    gather_parser = subparsers.add_parser("gather", help="Gather all TODOs in the project.")
    gather_parser.add_argument("directory", help="The project directory to scan for TODOs.")

    # Mark-fixed command
    mark_fixed_parser = subparsers.add_parser("fix", help="Mark a TODO as fixed.")
    mark_fixed_parser.add_argument("todo_number", type=int, help="The TODO number to mark as fixed.")

    # List command
    list_parser = subparsers.add_parser("list", help="List all TODOs in the database.")

    args = parser.parse_args()

    initialize_database()

    if args.command == "gather":
        todo_list = scan_project_for_todos(args.directory)
        save_todos_to_database(todo_list)
        generate_todo_report(todo_list)
    elif args.command == "fix":
        mark_todo_as_fixed(args.todo_number)
    elif args.command == "list":
        list_todos()