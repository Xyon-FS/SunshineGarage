FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends make gcc libc6-dev clang lld llvm nasm python3-numpy python3-pil unzip ca-certificates curl && rm -rf /var/lib/apt/lists/*
RUN curl -fsSL https://github.com/ps5-payload-dev/sdk/releases/download/v0.50/ps5-payload-sdk.zip -o /tmp/sdk.zip && echo "2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2  /tmp/sdk.zip" | sha256sum -c - && unzip -q /tmp/sdk.zip -d /opt
ENV PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk PYTHONDONTWRITEBYTECODE=1
WORKDIR /work/src
