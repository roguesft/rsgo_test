import os

def rename_files_to_lowercase():
    for filename in os.listdir("."):
        old_path = os.path.join(".", filename)

        if not os.path.isfile(old_path):
            continue

        new_filename = filename.lower()
        new_path = os.path.join(".", new_filename)

        if filename == new_filename:
            continue

        if os.path.exists(new_path):
            print(f"Skipped: {filename} (target already exists)")
            continue

        os.rename(old_path, new_path)
        print(f"Renamed: {filename} -> {new_filename}")

if __name__ == "__main__":
    rename_files_to_lowercase()
