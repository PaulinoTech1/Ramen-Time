INCLUDE PERFETTO MODULE android.power_rails;

SELECT raw_power_rail_name AS rail,
       power_rail_name AS name,
       COUNT(*) AS samples,
       ROUND(SUM(dur) / 1e9, 3) AS covered_seconds,
       ROUND(SUM(average_power * dur) / SUM(dur), 3) AS mean_mw
FROM android_power_rails_counters
WHERE dur > 0 AND average_power >= 0
GROUP BY track_id
ORDER BY raw_power_rail_name;
