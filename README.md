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




