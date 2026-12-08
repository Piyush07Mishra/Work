# TCP File Transfer Assignment (C)

A TCP version of the file-transfer assignment. It uses a sender, receiver, 1,024-byte read/write chunks, a filename/size header, and saves incoming files in `received_files/`.

## Build on macOS
From this folder, run:
```sh
./run.sh
```

## Test locally
Terminal 1:
```sh
./file_receiver
```
Terminal 2:
```sh
./file_sender
```
Enter `sample.txt`. The sender checks the entered path first, then `sender_files/<filename>`.

Copy your own MP3/MP4 files into `sender_files/`, then enter their filenames to transfer them. The program transfers media as bytes; it does not decode or play them.

## Send to another computer
Run the receiver on the destination computer. From the sender computer, use:
```sh
./file_sender RECEIVER_LAN_IP 9020
```
Both computers need network connectivity, and the receiver's firewall must allow TCP port 9020. Keep this demo on a trusted network.

## TCP vs UDP
TCP establishes a connection and provides reliable, ordered byte-stream delivery. TCP handles retransmissions at the transport layer, so this example does not implement UDP-style application ACK/retry logic. TCP does not preserve message boundaries: `send()` and `recv()` may handle partial data, so `send_all()` and `recv_all()` loop until the requested number of bytes has been sent or received.

The receiver reads a small header (magic marker, filename length, file size, filename), then reads exactly the announced number of file bytes. This is an educational example, not a production-hardened file-sharing service.
