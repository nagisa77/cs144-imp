#include "tcp_receiver.hh"
#include "wrapping_integers.hh"
#include <algorithm>
#include <cstdint>

using namespace std;

void TCPReceiver::receive( const TCPSenderMessage& message )
{
  if ( message.SYN && !isn_.has_value() ) {
    isn_ = message.seqno;
  }

  if ( isn_.has_value() ) {
    reassembler_.insert(
      message.seqno.unwrap( *isn_ + ( message.SYN ? 0 : 1 ), reassembler_.writer().bytes_pushed() ),
      message.payload,
      message.FIN );
  }

  if ( message.RST ) {
    reassembler_.reader().set_error();
  }
}

TCPReceiverMessage TCPReceiver::send() const
{

  std::optional<Wrap32> ackno {};
  if ( isn_.has_value() ) {
    ackno = Wrap32::wrap( 1 + reassembler_.writer().bytes_pushed() + ( reassembler_.writer().is_closed() ? 1 : 0 ),
                          *isn_ );
  }
  const uint64_t window_size
    = min( reassembler_.writer().available_capacity(), static_cast<uint64_t>( UINT16_MAX ) );
  return {
    .ackno = ackno, .window_size = static_cast<uint16_t>( window_size ), .RST = reassembler_.reader().has_error() };
}
