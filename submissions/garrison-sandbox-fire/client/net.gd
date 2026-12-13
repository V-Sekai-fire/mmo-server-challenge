extends Node
## The core frame stream over the bridge's WebSocket (docs/PROTOCOL.md): each
## frame is u16 len (bytes after it), u8 opcode, payload; little-endian.
signal opened
signal closed
signal frame(op: int, r: StreamPeerBuffer)

var ws := WebSocketPeer.new()
var rx := PackedByteArray()
var was_open := false

func open(url: String) -> void:
	ws.connect_to_url(url)

func _process(_dt: float) -> void:
	ws.poll()
	var st := ws.get_ready_state()
	if st == WebSocketPeer.STATE_OPEN and not was_open:
		was_open = true
		opened.emit()
	if st == WebSocketPeer.STATE_CLOSED and was_open:
		was_open = false
		closed.emit()
	while ws.get_available_packet_count() > 0:
		rx.append_array(ws.get_packet())
	var p := 0
	while rx.size() - p >= 2:
		var n := rx.decode_u16(p)
		if rx.size() - p - 2 < n:
			break
		var r := StreamPeerBuffer.new()
		r.big_endian = false
		r.data_array = rx.slice(p + 3, p + 2 + n)
		frame.emit(rx[p + 2], r)
		p += 2 + n
	if p > 0:
		rx = rx.slice(p)

## A frame's payload under construction.
static func payload() -> StreamPeerBuffer:
	var b := StreamPeerBuffer.new()
	b.big_endian = false
	return b

static func put_str(b: StreamPeerBuffer, s: String) -> void:
	var u := s.to_utf8_buffer().slice(0, 255)
	b.put_u8(u.size())
	b.put_data(u)

static func get_str(r: StreamPeerBuffer) -> String:
	var n := r.get_u8()
	return r.get_data(n)[1].get_string_from_utf8()

func send(op: int, b: StreamPeerBuffer = null) -> void:
	if ws.get_ready_state() != WebSocketPeer.STATE_OPEN:
		return
	var body := b.data_array if b else PackedByteArray()
	var out := PackedByteArray()
	out.resize(3)
	out.encode_u16(0, body.size() + 1)
	out[2] = op
	out.append_array(body)
	ws.send(out, WebSocketPeer.WRITE_MODE_BINARY)
