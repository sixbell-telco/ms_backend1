# bcg729_study

Start studying bcg729 library, used by linphone for encoding g729

 * https://gitlab.linphone.org/BC/public/bcg729

 To test the codec, the easiest and fastest it seem to be to use ```mediastreamer2```
 to create a play via RTP.

# Compilation

 ```
gcc -I/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/include main.c -o testPlay -L/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib -lmediastreamer -lortp -lbctoolbox -ldl -lpthread -lm
```

```
 export LD_LIBRARY_PATH=/home/christian/Sixbell/linphone/linphone-desktop/OUTPUT/desktop/lib:$LD_LIBRARY_PATH
```

# Dependencies


## All

It seems to download everything needed by linphone, which work for us, because our
app is taking the place of linphone

[this is the link](https://askubuntu.com/questions/770298/how-can-a-current-version-of-linphone-be-installed)

```
git clone git://git.linphone.org/linphone-desktop --recursive
```