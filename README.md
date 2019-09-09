# bcg729_study

Start studying bcg729 library, used by linphone for encoding g729

 * https://gitlab.linphone.org/BC/public/bcg729

 To test the codec, the easiest and fastest it seem to be to use ```mediastreamer2```
 to create a play via RTP.
 
# Codec support

 * G729
 * G711u
 * G711a

# Compilation

 ```
gcc -I/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/include main.c -o testPlay -L/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib -lmediastreamer -lortp -lbctoolbox -ldl -lpthread -lm
```

```
 export LD_LIBRARY_PATH=/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib:$LD_LIBRARY_PATH
```

## mediastreamer2

In 
```
/home/christian/Sixbell/linphone/linphone-desktop/linphone-sdk/mediastreamer2
```

Execute
```
cmake . -DCMAKE_INSTALL_PREFIX=/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop -DCMAKE_PREFIX_PATH=/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop -DENABLE_V4L=0 -DENABLE_SOUND=YES 
```
```
make 
make install
```

# Dependencies


## All

It seems to download everything needed by linphone, which work for us, because our
app is taking the place of linphone

[this is the link](https://askubuntu.com/questions/770298/how-can-a-current-version-of-linphone-be-installed)

```
git clone git://git.linphone.org/linphone-desktop --recursive
```


# Test

```
gst-launch-1.0 -v udpsrc port=6002 caps="application/x-rtp" ! rtpg729depay ! avdec_g729 ! autoaudiosink
```

# Installation

For a detail of ```mediastreamer2``` installation please refer to #10

# Profilings

 * check #7
 
For a good summary of the results
 * #8
 
With severals clients concurrently
 * #20
  
Using ```api_mr```
 * #23
