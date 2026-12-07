find . -type d -name 'obj_*_linux64' -prune -exec rm -rf {} +
find . -type f -name '*_linux64.mak' -delete
find . -type f -name '*.project' -delete
