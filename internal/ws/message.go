package ws

// error codes const
const (
	RoomFull       		= "room-full"
	UnknownType    		= "unknown-type"
	InvalidMessage 		= "invalid-message"
	PeerNotFound   		= "peer-not-found"
	PeerAlreadyInRoom 	= "peer-already-in-room"
	InternalError		= "internal-error"
)

// types const
const (
	Offer        = "offer"
	Answer       = "answer"
	Ice          = "ice"
	StateChanged = "state-changed"
	//server messages type
	Joined     = "joined"
	PeerJoined = "peer-joined"
	PeerLeft   = "peer-left"
	Error      = "error"
)

type Message struct {
	Type     string     `json:"type"`
	PeerID   string     `json:"peer_id,omitempty"`
	TargetID string     `json:"target_id,omitempty"`
	Name     string     `json:"name,omitempty"`
	Payload  *Payload   `json:"payload,omitempty"`
	Peers    []PeerInfo `json:"peers,omitempty"`
	Media    string     `json:"media,omitempty"`
	Enabled  *bool       `json:"enabled,omitempty"`
	Code     string     `json:"code,omitempty"`
	Message  string     `json:"message,omitempty"`
}

type PeerInfo struct {
	PeerId string `json:"peer_id"`
	Name   string `json:"name"`
}

type Payload struct {
	SDP       string `json:"sdp,omitempty"`
	Candidate string `json:"candidate,omitempty"`
	SdpMid    string `json:"sdp_mid,omitempty"`
}
