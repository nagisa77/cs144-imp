#include "tcp_sender.hh"
#include "tcp_sender_message.hh"
#include "wrapping_integers.hh"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <string>
#include <tcp_config.hh>

using namespace std;

// How many sequence numbers are outstanding?
uint64_t TCPSender::sequence_numbers_in_flight() const
{
  return next_seqno_ - acked_seqno_;
}

// How many consecutive retransmissions have happened?
uint64_t TCPSender::consecutive_retransmissions() const
{
  return consecutive_retransmissions_;
}

void TCPSender::push( const TransmitFunction& transmit )
{
  uint64_t window_size = window_size_;
  if ( sequence_numbers_in_flight() == 0 ) {
    window_size = max( window_size, static_cast<uint64_t>( 1 ) );
  }
  if ( window_size > sequence_numbers_in_flight() ) {
    uint64_t bytes_poped = 0;
    const uint64_t bytes_max_pop = window_size - sequence_numbers_in_flight();
    while ( bytes_poped < bytes_max_pop ) {
      const bool syn = next_seqno_ == 0;
      std::string bytes = std::string( input_.reader().peek() );
      uint64_t bytes_pop_from_input = min( bytes.size(), bytes_max_pop - bytes_poped - ( syn ? 1 : 0 ) );
      bytes_pop_from_input = min( bytes_pop_from_input, TCPConfig::MAX_PAYLOAD_SIZE );

      if ( bytes.size() != bytes_pop_from_input ) {
        bytes = bytes.substr( 0, bytes_pop_from_input );
      }
      input_.reader().pop( bytes_pop_from_input );

      TCPSenderMessage message { .seqno = Wrap32::wrap( next_seqno_, isn_ ),
                                 .SYN = syn,
                                 .payload = std::string( bytes ),
                                 .FIN = false,
                                 .RST = input_.has_error() };
      const bool fin = ( message.sequence_length() + bytes_poped < bytes_max_pop )
                 && ( fin_sent_ ? false : input_.reader().is_finished() );
      message.FIN = fin; // fin 根据还有有空间放再决定
      if ( fin ) {
        fin_sent_ = true;
      }

      if ( message.sequence_length() == 0 ) {
        break;
      }

      transmit( message );
      sender_message_in_flight_.push( message );

      bytes_poped += message.sequence_length();
      next_seqno_ += message.sequence_length();
      timer_running_ = true;
    }
  }
}

TCPSenderMessage TCPSender::make_empty_message() const
{
  TCPSenderMessage message = { .seqno = Wrap32::wrap( next_seqno_, isn_ ),
                               .SYN = false,
                               .payload = "",
                               .FIN = false,
                               .RST = input_.has_error() };

  return message;
}

void TCPSender::receive( const TCPReceiverMessage& msg )
{
  window_size_ = msg.window_size;

  if ( msg.RST ) {
    input_.set_error();
  }

  if ( msg.ackno.has_value() ) {
    const uint64_t ack = msg.ackno->unwrap( isn_, next_seqno_ );

    if ( ack > next_seqno_ ) {
      return;
    }

    bool valid_ack = false;
    while ( !sender_message_in_flight_.empty()
            && ( ( sender_message_in_flight_.front().seqno.unwrap( isn_, next_seqno_ )
                     + sender_message_in_flight_.front().sequence_length()
                   <= ack ) ) ) {
      const TCPSenderMessage message = sender_message_in_flight_.front();
      sender_message_in_flight_.pop();
      acked_seqno_ += message.sequence_length();

      valid_ack = true;
    }

    if ( valid_ack ) {
      current_RTO_ms_ = initial_RTO_ms_;
      elapsed_ms_ = 0;
      consecutive_retransmissions_ = 0;
      timer_running_ = sequence_numbers_in_flight() != 0;
    }
  }
}

void TCPSender::tick( uint64_t ms_since_last_tick, const TransmitFunction& transmit )
{
  if ( !timer_running_ ) {
    return;
  }

  elapsed_ms_ += ms_since_last_tick;

  if ( elapsed_ms_ >= current_RTO_ms_ ) {
    transmit( sender_message_in_flight_.front() );
    elapsed_ms_ = 0;
    if ( window_size_ != 0 ) {
      current_RTO_ms_ *= 2;
      consecutive_retransmissions_++;
    }
  }
}
