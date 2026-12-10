#include "byte_stream.hh"
#include <string>
#include <string_view>

using namespace std;

ByteStream::ByteStream( uint64_t capacity ) : capacity_( capacity ) {}

void Writer::innerPush( const string& data )
{
  if ( data.empty() ) {
    return;
  }
  bytes_.push( data );
  bytes_pushed_ += data.size();
}

// Push data to stream, but only as much as available capacity allows.
void Writer::push( const string& rawdata )
{
  // 需要截断
  if ( rawdata.size() > available_capacity() ) {
    innerPush( rawdata.substr( 0, available_capacity() ) );
  } else {
    innerPush( rawdata );
  }
}

// Signal that the stream has reached its ending. Nothing more will be written.
void Writer::close()
{
  is_close_ = true;
}

// Has the stream been closed?
bool Writer::is_closed() const
{
  return is_close_;
}

// How many bytes can be pushed to the stream right now?
uint64_t Writer::available_capacity() const
{
  return capacity_ - ( bytes_pushed_ - bytes_poped_ );
}

// Total number of bytes cumulatively pushed to the stream
uint64_t Writer::bytes_pushed() const
{
  return bytes_pushed_;
}

// Peek at the next bytes in the buffer -- ideally as many as possible.
// It's not required to return a string_view of the *whole* buffer, but
// if the peeked string_view is only one byte at a time, it will probably force
// the caller to do a lot of extra work.
string_view Reader::peek() const
{
  if ( bytes_.empty() ) {
    return {};
  }
  return string_view { bytes_.front() }.substr( front_bytes_pushed_ );
}

// Remove `len` bytes from the buffer.
void Reader::pop( uint64_t len )
{
  while ( len > 0 ) {
    if ( bytes_.front().size() - front_bytes_pushed_ <= len ) {
      const auto offset = bytes_.front().size() - front_bytes_pushed_;
      len -= offset;
      bytes_poped_ += offset;
      bytes_.pop();
      front_bytes_pushed_ = 0;
    } else {
      bytes_poped_ += len;
      front_bytes_pushed_ += len;
      len = 0;
    }
  }
}

// Is the stream finished (closed and fully popped)?
bool Reader::is_finished() const
{
  return is_close_ && bytes_pushed_ == bytes_poped_;
}

// Number of bytes currently buffered (pushed and not popped)
uint64_t Reader::bytes_buffered() const
{
  return bytes_pushed_ - bytes_poped_;
}

// Total number of bytes cumulatively popped from stream
uint64_t Reader::bytes_popped() const
{
  return bytes_poped_;
}
