#!/usr/bin/env bash
# 1,000 players at once at the gather point (940, 5000), 60 s judged: old (bab50fa) then main.
for v in old main; do
	SRV_FLAGS="--spawn-gather 940,5000" /tmp/gl/local.sh /tmp/gl/srv-gather-$v 42 --mode hold --count 1000 --secs 60 --warmup instant >/tmp/gl/gather-$v.bot.log 2>&1
	cp /tmp/gl/server-42.log /tmp/gl/gather-$v.server.log
	sleep 3
done
echo GATHER-DONE
