# ms_backend

HMP backend with ```mediastreamer``` support e.g. ortp, bcg729. It gives HMP support for
codec G729.

# Media functions

 * Play G729
 * Multiplay G729
## Record G729

 * Record G729, does not save ```.wav``` format, saves ```pcm``` format.
 * To transform the file created could be transform to wav format with the following 
command
```bash
ffmpeg -f s16le -ar 8k -ac 1 -i source.wav_1.wav destination.wav
```

Where ```source.wav_1.wav``` is the pcm raw file and ```destination.wav``` is the
file with wav format.

# Compilation (Deprecated)

## No cmake

 ```bash
gcc -I/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/include main.c -o testPlay -L/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib -lmediastreamer -lortp -lbctoolbox -ldl -lpthread -lm
```

```bash
 export LD_LIBRARY_PATH=/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib:$LD_LIBRARY_PATH
```

## Cmake(Ubuntu 20.04)

```bash
cp CMakeLists.txt.ubuntu.2004 CMakeLists.txt
```

```bash
cmake -DCMAKE_MODULE_PATH=$DEPLOY_DIR/share/cmake/Modules -DCMAKE_INSTALL_PREFIX=$DEPLOY_DIR -DRECURSIVE_BUILD=OFF .
make clean
make
```

 **Note: change link_directories and include_directories to where to deploy linphone-desktop**

## mediastreamer2

In 
```bash
/home/christian/Sixbell/linphone/linphone-desktop/linphone-sdk/mediastreamer2
```

Execute
```bash
cmake . -DCMAKE_INSTALL_PREFIX=/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop -DCMAKE_PREFIX_PATH=/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop -DENABLE_V4L=0 -DENABLE_SOUND=YES 
```
```bash
make 
make install
```

# Dependencies


## All

It seems to download everything needed by linphone, which work for us, because our
app is taking the place of linphone

[this is the link](https://askubuntu.com/questions/770298/how-can-a-current-version-of-linphone-be-installed)

```bash
git clone git://git.linphone.org/linphone-desktop --recursive
```


# Test

```bash
gst-launch-1.0 -v udpsrc port=6002 caps="application/x-rtp" ! rtpg729depay ! avdec_g729 ! autoaudiosink
```

# Installation

For a detail of ```mediastreamer2``` installation please refer to #10

# Profilings 

## Play G729

 * check #7
 
For a good summary of the results
 * #8
 
With severals clients concurrently
 * #20
  
Using ```api_mr```
 * #23
 
## Bargein G729 RFC2833

 * check #28

 * with ```api_mr``` check #29

# MESSAGES SUPPORTED 

Check proto file [hmp_backend.proto](hmp_backend.proto)

# Support RTCP G729

  - check issue #52

## List of stats supported

### Sender Report

 Check #52

 * Sender's packets count
 * Sender's octet count 

### Possible stats to send or report

 Check #53
