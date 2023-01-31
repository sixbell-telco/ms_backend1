# ms_backend

## Table of contens

* [Overview](#overview)
  * [Media Functions](#media-functions)
* [Requirements](requeriments)
  * [Sixdevel](#sixdevel)
    * [Compilation](#compilation)
    * [Instalation](#instalation)
    * [Dependencies](#dependencies)
  * [MediaStreamer](#mediastreamer)
    * [Download and Instalation](#download-and-instalation)


## Overview

HMP backend with ```mediastreamer``` support e.g. ortp, bcg729. It gives HMP support for codec G729.

### Media Functions

 * Play G729
 * Multiplay G729
 * Record G729

## Requeriments

### Sixdevel

For the compilation of ```ms_backend```, it is necessary to have sixdevel dependencies loaded in the workbench.

you have to clone the repository in your working environment:

in some directory of your environment:
```bash
cd ~/
git clone https://gitlab.com/sixbell/componentes/sixdevel.git
```

To perform the compilation and installation you must do the following:

#### Compilation

* To compile the following command must be entered in the sixdevel directory, the directory is:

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
make run
```

#### Dependencies

* You should add to your environment the variables in ***[variables.env](variables.env)***, the ones that you can modified are
  * ```BUILD_TMP_DIR```: Path where dependencies are downloaded
  * ```DEPLOY_DIR```: Path where dependencies are installed
  * Also you can point the variables to any branch of your dependencies, usually is a specific ```tag``` or ```develop``` branch

so that the terminal where the ms backend will be compiled should enter the following command so that the system recognizes the environment variables:

```bash
source ~/sixdevel/variables.env
```

### MediaStreamer

#### Download and Instalation

To perform the installation you must follow the following steps:

* clone the git repository containing the linphone library, which contains the necessary mediastreamer dependencies, in desired directory:
```bash
cd ~/
git clone https://gitlab.linphone.org/BC/public/linphone-desktop.git --recursive
```
* enter the repository folder:
```bash
cd linphone-desktop
```

* inside the folder create build folder and access it:
```bash
mkdir build && cd build
```

* configure build parameters and cmake executables:
```bash
cmake .. -DCMAKE_BUILD_PARALLEL_LEVEL=10 -DCMAKE_BUILD_TYPE=RelWithDebInfo
```
* compile library:
```bash
cmake --build . --target install --parallel 10 --config RelWithDebInfo
```






