// persistent_stats.h
#ifndef PERSISTENT_STATS_H
#define PERSISTENT_STATS_H

#include <ortp/rtp.h>
#include <ortp/rtpsession.h>

typedef struct persistent_jitter_stats {
  uint32_t max_jitter;    /* biggest interarrival jitter across sessions */
  uint64_t sum_jitter;    /* cumulative sum of all jitter across sessions */
  uint64_t max_jitter_ts; /* timestamp of the biggest jitter seen */
  float avg_jitter_buffer_size_ms; /* average jitter buffer size across sessions
                                    */
  unsigned int session_count;      /* number of sessions tracked */
} persistent_jitter_stats_t;

typedef struct stats_tracker {
  persistent_jitter_stats_t jitter_stats;
  void (*on_session_destroyed)(struct stats_tracker *tracker,
                               RtpSession *session);
  void (*on_session_created)(struct stats_tracker *tracker,
                             RtpSession *session);
} stats_tracker_t;

/* Create a new statistics tracker */
stats_tracker_t *stats_tracker_new(void);

/* Destroy the statistics tracker */
void stats_tracker_destroy(stats_tracker_t *tracker);

/* Update tracker with current session stats before destruction */
void stats_tracker_update_from_session(stats_tracker_t *tracker,
                                       RtpSession *session);

/* Get current cumulative statistics */
void stats_tracker_get_stats(stats_tracker_t *tracker,
                             persistent_jitter_stats_t *stats);

/* Reset cumulative statistics */
void stats_tracker_reset(stats_tracker_t *tracker);

#endif /* PERSISTENT_STATS_H */
