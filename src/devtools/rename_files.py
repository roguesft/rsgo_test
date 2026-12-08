
import os
import uuid

def rename_files_to_lowercase():
    for root, dirs, files in os.walk("."):
        for filename in files:
            if filename == filename.lower():
                continue

            old_path = os.path.join(root, filename)
            new_path = os.path.join(root, filename.lower())

            temp_path = os.path.join(
                root, f".rename_{uuid.uuid4().hex}"
            )

            try:
                os.rename(old_path, temp_path)
                os.rename(temp_path, new_path)

                print(f"Renamed: {filename} -> {filename.lower()}")

            except OSError as e:
                print(f"Failed: {old_path}: {e}")

                if os.path.exists(temp_path):
                    os.rename(temp_path, old_path)


if __name__ == "__main__":
    rename_files_to_lowercase()
