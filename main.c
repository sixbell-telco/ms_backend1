#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msrtp.h>
#include <mediastreamer2/mssndcard.h>
#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

static MSFactory *_factory = NULL;

int main() {
  int i;
  ms_base_init();

  _factory = ms_factory_new_with_voip();

  MSSndCard *sndcard = ms_snd_card_manager_get_default_playback_card(
      ms_factory_get_snd_card_manager(_factory));
  if (sndcard == NULL) {
    fprintf(stderr, "[ERROR] not able to get a soundcard\n");
    return -1;
  }

  /*audio capture filter */
  MSFilter *soundread = ms_snd_card_create_reader(sndcard);
  if (soundread == NULL) {
    fprintf(stderr, "[ERROR] not able to get a sound reader\n");
    return -1;
  }

  MSFilter *encoder = ms_factory_create_encoder(_factory, "PCMU");
  if (encoder == NULL) {
    fprintf(stderr, "[ERROR] not able to get an encoder\n");
    return -1;
  }

  MSFilter *rtpsend = ms_filter_new(MS_RTP_RECV_ID);
  if (rtpsend == NULL) {
    fprintf(stderr, "[ERROR] not able to get a rtpsend\n");
    return -1;
  }

  /*create RPT session with oRTP */
  RtpSession *rtp_session = rtp_session_new(RTP_SESSION_SENDONLY);
  if (rtp_session == NULL) {
    fprintf(stderr, "[ERROR] not able to get a rtp session\n");
    return -1;
  }
  printf("0\n");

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