# Garrison — top-down MMO on the Tidepool fork

Garrison is a top-down survival MMO built on the frozen Tidepool core. Its
server is a FoundationDB layer on the challenge's UDP ports (`server/`, C++):
Tidepool's game, its rows committed to FoundationDB 8.0.1 every tick, the tick
run on all cores as coloured blocks. `install.sh` sets up a Nix devshell
(`flake.nix`); `run.sh` starts the run's own FoundationDB.
