<p align="center">
     <img alt="logo" src="doc/assets/logo.png" width="75%" align="center"/>
</p>

## Introduction ##

AQUA is designed for local IPC using shared memory; the design is created and aims for interoperability. It uses a custom protocol DSP (Driver Service Protocol).

## Building ##

### Project structure ###

```
aqua
├── core/
│   ├── client/
│   └── service/
├── include/
├── platform/
│   ├── include/
│   ├── linux/
│   └── windows/
├── utils/
├── initializer/
├── containers/
├── test/
└── doc/
```

__NOTE__: All the commands below should be used in the root directory.

### Linux ###

#### Production ####

```
$ rm -rf build
$ cmake -B build -DCMAKE_BUILD_TYPE=Release
$ cmake --build build -j$(nproc)
```

#### Development ####

```
$ rm -rf build
$ cmake -B build -DCMAKE_BUILD_TYPE=Debug
$ cmake --build build -j$(nproc)
```

### Windows ###


#### Production ####

```
$ rm -rf build
$ cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
$ cmake --build build -j<proc-number>
```

#### Development ####

```
$ rm -rf build
$ cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
$ cmake --build build -j<proc-number>
```


## Usage ##

### Linux ###

```
$ export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:<absolute-path-to-build-lib-directory-after-cmake-build> # for dynamic library
```

### Windows ###

__NOTE__: Copy the library from _<absolute-path-to-build-lib-directory-after-cmake-build>_ to proper directory or link it properly when creating the client.
