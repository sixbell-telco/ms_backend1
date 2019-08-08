#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msrtp.h>
#include <mediastreamer2/mssndcard.h>
#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

int main() {
  int i;
  ms_base_init();

  MSSndCard *sndcard;
  MSSndCardManager *sndcardManager = ms_snd_card_manager_get();
  if (sndcardManager == NULL) {
    fprintf(stderr, "[ERROR] not able to get a soundcard manager\n");
    return -1;
  }

  sndcard = ms_snd_card_manager_get_default_card(sndcardManager);

  printf("0\n");
  /*audio capture filter */
  MSFilter *soundread = ms_snd_card_create_reader(sndcard);
  MSFilter *encoder = ms_filter_create_encoder("PCMU");
  MSFilter *rtpsend = ms_filter_new(MS_RTP_RECV_ID);

  /*create RPT session with oRTP */
  RtpSession *rtp_session = rtp_session_new(RTP_SESSION_SENDONLY);

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  printf("1\n");

  int sr = 8000;
  int chan = 1;

  ms_filter_call_method(soundread, MS_FILTER_SET_SAMPLE_RATE, &sr);
  ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);
  printf("2\n");

  ms_filter_link(soundread, 0, encoder, 0);
  ms_filter_link(encoder, 0, rtpsend, 0);

  MSTicker *ticker = ms_ticker_new();
  ms_ticker_attach(ticker, soundread);

  return 0;
}