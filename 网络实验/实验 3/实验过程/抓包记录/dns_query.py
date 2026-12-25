import socket
import struct

server = ('10.10.0.114', 53)
header = struct.pack('!6H', 0x3303, 0x0100, 1, 0, 0, 0)
question = b'\x07example\x03com\x00' + struct.pack('!HH', 1, 1)
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as client:
    client.bind(('10.99.243.7', 53303))
    client.settimeout(4)
    client.connect(server)
    print('query:', client.send(header + question), (header + question).hex())
    reply = client.recv(4096)
    transaction, flags, queries, answers, _, _ = struct.unpack('!6H', reply[:12])
    print('response:', len(reply), reply.hex())
    assert transaction == 0x3303 and flags & 0x8000 and queries == 1
    print('RCODE =', flags & 15, 'answers =', answers)
