#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msrtp.h>
#include <mediastreamer2/mssndcard.h>
#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

int main() {
  int i;
  ms_base_init();

  MSSndCard *sndcard;
  sndcard = ms_snd_card_manager_get_default_card(ms_snd_card_manager_get());

  /*audio capture filter */
  MSFilter *soundread = ms_snd_card_create_reader(sndcard);
  MSFilter *encoder = ms_filter_create_encoder("PCMU");
  MSFilter *rtpsend = ms_filter_new(MS_RTP_RECV_ID);

  /*create RPT session with oRTP */
  RtpSession *rtp_session = rtp_session_new(RTP_SESSION_SENDONLY);

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  int sr = 8000;
  int chan = 1;

  ms_filter_call_method(soundread, MS_FILTER_SET_SAMPLE_RATE, &sr);
  ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);

  ms_filter_link(soundread, 0, encoder, 0);
  ms_filter_link(encoder, 0, rtpsend, 0);

  MSTicker *ticker = ms_ticker_new();
  ms_ticker_attach(ticker, soundread);

  return 0;
}