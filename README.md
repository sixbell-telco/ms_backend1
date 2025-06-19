# ms_backend

## Table of contens

- [Overview](#overview)
  - [Media Functions](#media-functions)
- [Requirements](requeriments)
  - [Sixdevel](#sixdevel)
    - [Compilation](#compilation)
    - [Instalation](#instalation)
    - [Dependencies](#dependencies)
  - [MediaStreamer](#mediastreamer)
    - [Download and Instalation](#download-and-instalation)
- [Instalation MediaStreamer Backend](#instalation-mediastreamer-backend)
  - [Compilation](#compilation)
  - [Instalation](#instalation)
- [Test and Run](#test-and-run)
- [Profilings](#profilings)
  - [Play G739](#play-g739)
  - [Bargein G729 RFC2833](#bargein-g729-rfc2833)
- [Messages Supported](#messages-supported)
- [Support RTCP G729](#support-rtcp-g729)
  - [List of Stats Supported](#list-of-stats-supported)
    - [Sender Report](#sender-report)
    - [Possible Stats to Send or Report](#possible-stats-to-send-orrreport)

## Overview

HMP backend with `mediastreamer` support e.g. ortp, bcg729. It gives HMP support for codec G729.

### Media Functions

- Play G729
- Multiplay G729
- Record G729

## Requeriments

### Sixdevel

For the compilation of `ms_backend`, it is necessary to have sixdevel dependencies loaded in the workbench.

you have to clone the repository in your working environment:

in some directory of your environment:

```bash
cd ~/
git clone https://gitlab.com/sixbell/componentes/sixdevel.git
```

To perform the compilation and installation you must do the following:

#### Compilation

- To compile the following command must be entered in the sixdevel directory, the directory is:

```bash
cd ~/sixdevel/
```

to perform build configuration, the following command should be entered:

```bash
cmake -DCMAKE_MODULE_PATH=$DEPLOY_DIR/share/cmake/Modules -DCMAKE_INSTALL_PREFIX=$DEPLOY_DIR -DRECURSIVE_BUILD=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON .
```

#### Instalation

the following command should be executed:

```bash
make install
```

#### Dependencies

- You should add to your environment the variables in **_[variables.env](variables.env)_**, the ones that you can modified are
  - `BUILD_TMP_DIR`: Path where dependencies are downloaded
  - `DEPLOY_DIR`: Path where dependencies are installed
  - Also you can point the variables to any branch of your dependencies, usually is a specific `tag` or `develop` branch

so that the terminal where the ms backend will be compiled should enter the following command so that the system recognizes the environment variables:

```bash
source ~/sixdevel/variables.env
```

### MediaStreamer

Last information on this is in issue #82, the following is deprecated information.

#### Download and Instalation

To perform the installation you must follow the following steps:

- clone the git repository containing the linphone library, which contains the necessary mediastreamer dependencies, in desired directory:

```bash
cd ~/
git clone https://gitlab.linphone.org/BC/public/linphone-desktop.git --recursive
```

- enter the repository folder:

```bash
cd linphone-desktop
```

- inside the folder create build folder and access it:

```bash
mkdir build && cd build
```

- configure build parameters and cmake executables:

```bash
cmake .. -DCMAKE_BUILD_PARALLEL_LEVEL=10 -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

- compile library:

```bash
cmake --build . --target install --parallel 10 --config RelWithDebInfo
```

- install library

```bash
make install
```

## Instalation MediaStreamer Backend

### Compilation

In cmakelist you must modify line 15, which includes the local directory where the mediastreamer library is loaded:

```
INCLUDE_DIRECTORIES(~/linphone-desktop/build/linphone-sdk/desktop/include)
```

also in ubuntu to carry out these tests you must comment the BUILD_REQUIRE of ffmpeg, mediastreamer (we import it directly from its directory) and boost169

Also in the section, HMPSX Backend Server Executable, a LINK must be added to the library directory:

```
LINK_DIRECTORIES(/home/danyba/SIXBELL/linphone-desktop/build/OUTPUT/lib)
```

Also add in TARGET_LINK_LIBRARIES in the first 2 lines: `mediastreamer ortp`, remaining as follows at the end of the CmakeList:

```
TARGET_LINK_LIBRARIES( hmpsx_msbackend_server
  mediastreamer
  ortp
  boost_log
  boost_log_setup
  boost_system
  boost_thread
  boost_program_options
  protobuf
  pthread
)
```

After the configuration of the Cmakelist, the following sixdevel dependency configuration command must be entered:

```bash
source ~/sixdevel/variables.env
```

Next you must configure the cmake compilation parameters:

```bash
cd ~/ms_backend/
cmake -DCMAKE_MODULE_PATH=$DEPLOY_DIR/share/cmake/Modules -DCMAKE_INSTALL_PREFIX=$DEPLOY_DIR -DRECURSIVE_BUILD=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON .
```

post to generate executables:

```bash
cmake build .
```

### Instalation

To install the library you must execute in ms_backend the following command:

```bash
make install
```

## Test and Run

To carry out the execution tests, the following repositories must be available in the work environment:

- [api_mr](https://gitlab.com/sixbell/productos/hmp/api_mr.git)
- [hmp_api_mr_load_tester](https://gitlab.com/sixbell/productos/hmp/hmp_api_mr_load_tester.git)
- [ms_backend](https://gitlab.com/sixbell/productos/hmp/ms_backend)

You must execute the following 4 commands in different terminals:

- In the first terminal, run api_mr:

```bash
cd ~/api_mr/v6/cmd/api/
./api
```

- In the second terminal, run backend_simulator:

```bash
cd ~/api_mr/v6/cmd/backend_simulator/
./backend_simulator
```

- In the third terminal, run ms_backend:

```bash
cd ~/ms_backend/
./hmpsx_msbackend_server
```

- in the fourth terminal, run hmp_api_mr_load_tester:

```bash
cd ~/hmp_api_mr_load_tester/
./hmp_api_mr_load_tester -codec 18 -file 123456.wav
```

in the latter it can be any .wav file found in the ms_backend folder
when starting step 4 the simulation of terminal 4, indicating execution LOG in all terminals, an example execution is:
<img src='doc/img/HMP.png'>

## Profilings

### Play G729

- check #7

For a good summary of the results

- #8

With severals clients concurrently

- #20

Using `api_mr`

- #23

### Bargein G729 RFC2833

- check #28

- with `api_mr` check #29

## Messages Supported

Check proto file [hmp_backend.proto](hmp_backend.proto)

## Support RTCP G729

- check issue #52

### List of Stats Supported

#### Sender Report

Check #52

- Sender's packets count
- Sender's octet count

#### Possible Stats to Send or Report

Check #53

