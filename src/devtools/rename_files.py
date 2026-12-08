
import os
import re

def process_files(directory):
    scanned = 0
    updated = 0

    pattern = re.compile(
        rb'(#\s*include\s*[<"])([^>"]+)([>"])',
        re.IGNORECASE
    )

    for root, dirs, files in os.walk(directory):
        for filename in files:
            filepath = os.path.join(root, filename)
            scanned += 1

            try:
                with open(filepath, "rb") as f:
                    content = f.read()

                new_content = pattern.sub(
                    lambda m: m.group(1) + m.group(2).lower() + m.group(3),
                    content
                )

                if new_content != content:
                    with open(filepath, "wb") as f:
                        f.write(new_content)

                    updated += 1
                    print(f"Updated: {filepath}")

            except OSError as e:
                print(f"Skipped: {filepath}: {e}")

    print("\nFinished!")
    print(f"Files scanned: {scanned}")
    print(f"Files updated: {updated}")


if __name__ == "__main__":
    process_files(".")
