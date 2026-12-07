#include "wrapping_integers.hh"
#include <cstdint>

using namespace std;

Wrap32 Wrap32::wrap( uint64_t n, Wrap32 zero_point )
{
  return zero_point + n;
}

uint64_t Wrap32::unwrap( Wrap32 zero_point, uint64_t checkpoint ) const
{
  const uint64_t round = static_cast<uint64_t>( UINT32_MAX ) + 1;
  const uint64_t mod_checkpoint = checkpoint % round;
  const uint64_t div_checkpoint = checkpoint / round;
  const uint64_t offset = raw_value_ - zero_point.raw_value_;

  if ( mod_checkpoint > offset ) {
    if ( mod_checkpoint - offset < offset + round - mod_checkpoint ) {
      return offset + ( div_checkpoint * round );
    }
    return offset + ( ( div_checkpoint + 1 ) * round );
  }
  if ( offset - mod_checkpoint < mod_checkpoint + round - offset || div_checkpoint == 0 ) {
    return offset + ( div_checkpoint * round );
  }
  return offset + ( ( div_checkpoint - 1 ) * round );
}