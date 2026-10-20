#! /bin/sh
echo "Generate RPC interfaces"
./erpcgen -o erpc_api/ wifi_audio.erpc
if [ $? -eq 0 ]; then
    echo "RPC interfaces generated in erpc_api/ folder"
else
    echo "Failed to generate RPC interfaces"
fi
