#ifndef __MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__
#define __MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__

#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>
#include <mediastreamer2/mssndcard.h>
#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

#include <condition_variable>

struct UserData {
  UserData();
  ~UserData();

  std::condition_variable cv;
  std::mutex mx;
  bool ready;
};

void callback(void *user_data, MSFilter *f, unsigned int event,
              void *eventdata);

int play(std::string ip, int port);

#endif  //__MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__