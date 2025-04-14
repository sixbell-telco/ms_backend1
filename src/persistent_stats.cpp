// persistent_stats.c
#include "persistent_stats.hpp"
#include <memory.h>
#include <ortp/rtpsession.h>
#include <stdlib.h>

stats_tracker_t *stats_tracker_new(void) {
  printf("!!!!!!!!tracker created!!!!!!!!!\n");
  stats_tracker_t *tracker = (stats_tracker_t *)malloc(sizeof(stats_tracker_t));
  if (tracker) {
    memset(tracker, 0, sizeof(stats_tracker_t));
  }
  return tracker;
}

void stats_tracker_destroy(stats_tracker_t *tracker) {
  if (tracker) {
    free(tracker);
  }
}

void stats_tracker_update_from_session(stats_tracker_t *tracker,
                                       RtpSession *session) {
  if (!tracker || !session)
    return;

  jitter_stats_t *session_stats = &session->rtp.jitter_stats;
  persistent_jitter_stats_t *persistent_stats = &tracker->jitter_stats;

  /* Update maximum jitter if current session has higher value */
  if (session_stats->max_jitter > persistent_stats->max_jitter) {
    persistent_stats->max_jitter = session_stats->max_jitter;
    persistent_stats->max_jitter_ts = session_stats->max_jitter_ts;
  }

  /* Update cumulative jitter sum */
  persistent_stats->sum_jitter += session_stats->sum_jitter;

  /* Update average jitter buffer size */
  float total_buffer_size = persistent_stats->avg_jitter_buffer_size_ms *
                            persistent_stats->session_count;
  total_buffer_size += session_stats->jitter_buffer_size_ms;
  printf("session count %d\n", persistent_stats->session_count);
  persistent_stats->session_count++;
  printf("session count %d\n", persistent_stats->session_count);
  persistent_stats->avg_jitter_buffer_size_ms =
      total_buffer_size / persistent_stats->session_count;
}

void stats_tracker_get_stats(stats_tracker_t *tracker,
                             persistent_jitter_stats_t *stats) {
  if (!tracker || !stats)
    return;
  memcpy(stats, &tracker->jitter_stats, sizeof(persistent_jitter_stats_t));
}

void stats_tracker_reset(stats_tracker_t *tracker) {
  if (!tracker)
    return;
  memset(&tracker->jitter_stats, 0, sizeof(persistent_jitter_stats_t));
}
