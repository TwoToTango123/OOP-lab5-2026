FROM mcr.microsoft.com/devcontainers/cpp:noble

USER root
RUN apt-get update \
    && apt-get install -y --no-install-recommends libgtest-dev \
    && rm -rf /var/lib/apt/lists/*
