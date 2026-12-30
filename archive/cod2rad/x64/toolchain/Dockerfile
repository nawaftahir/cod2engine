# The x64 compiler of Visual Studio 2005 Beta 2 (cl 14.00.50215.44) under Wine 5, on top of the image of ../../../cod2radiant.
# vs8/ comes from from_disc.sh. Local image only: these are Microsoft's files.
FROM cod2-radiant-msvc71
COPY vs8 /opt/vs8
# cl needs the C runtime of this beta and the crypto provider
RUN d=$(ls -d /root/.wine/drive_c/windows/winsxs/x86_microsoft.vc80.crt_*) && cp /opt/vs8/vc/bin/x86_amd64/msvcr80.dll /opt/vs8/vc/bin/x86_amd64/msvcp80.dll $d/
ENV WINEDLLOVERRIDES=msvcr80,msvcp80=n
ENV INCLUDE=Z:\\opt\\vs8\\vc\\include;Z:\\opt\\vs8\\vc\\platformsdk\\include
ENV LIB=Z:\\opt\\vs8\\vc\\lib\\amd64;Z:\\opt\\vs8\\vc\\platformsdk\\lib\\amd64
RUN cd /tmp && wine regsvr32 rsaenh.dll; wineserver -w; grep -q "Provider Types" /root/.wine/system.reg
