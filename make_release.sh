cd /builder/build
cmake .. -DBUILD_BUNDLED=true
cd src/c++
make -j
cd /builder

rm -rf /builder/artifact/*
mkdir -p /builder/artifact/lib
cd artifact
cp /builder/build/src/c++/copy /builder/artifact/
lddtree -l copy | \
 grep -vE 'artifact/copy|libc\.so|libm\.so|libdl\.so|libpthread\.so|librt\.so|ld-linux' | \
 xargs -I '{}' cp -v '{}' ./lib/
find ./lib -type f -name "*.so*" -exec patchelf --set-rpath '$ORIGIN' {} \;