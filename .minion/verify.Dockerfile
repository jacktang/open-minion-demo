# The tools for Open Minion's inner loop: the format and unit checks CI runs, without the simulator.
# Build it on the worker from a trusted checkout:
#   docker build -f .minion/verify.Dockerfile -t open-minion-demo-verify .minion
FROM ubuntu:24.04
RUN apt-get update \
 && apt-get install -y --no-install-recommends clang-format g++ \
 && rm -rf /var/lib/apt/lists/*
