# ms_backend

## Overview

HMP backend with ```mediastreamer``` support e.g. ortp, bcg729. It gives HMP support for codec G729.

### Media functions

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


