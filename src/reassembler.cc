#include "reassembler.hh"
#include "debug.hh"
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

using namespace std;

void Reassembler::innerInsert( uint64_t first_index, const std::string& rawData, bool is_last_substring )
{
  auto insert_right_index = first_index + rawData.size();
  auto available_right_index = first_not_reorganized_index_ + output_.writer().available_capacity();

  if ( is_last_substring ) {
    last_index_ = insert_right_index;
  }

  if ( insert_right_index <= first_not_reorganized_index_ || first_index >= available_right_index ) {
    return;
  }
  const int sub_left_data_pos
    = max( 0, static_cast<int>( first_not_reorganized_index_ ) - static_cast<int>( first_index ) );
  const int sub_right_data_pos
    = max( 0, static_cast<int>( insert_right_index ) - static_cast<int>( available_right_index ) );
  std::string data = rawData.substr( sub_left_data_pos, rawData.size() - sub_left_data_pos - sub_right_data_pos );
  first_index = max( first_index, first_not_reorganized_index_ );
  auto right_index = min( insert_right_index, available_right_index );

  /////////////////////

  auto left_interval = intervals_.lower_bound( first_index );
  if ( left_interval != intervals_.begin() ) {
    --left_interval;
  }

  uint64_t cursor = first_index;
  vector<IntervalBytes> intervals_to_insert;
  for ( auto it = left_interval; it != intervals_.end(); ++it ) {
    if ( it->second.left < cursor ) {
      if ( it->second.right <= cursor ) {
        continue;
      }
      cursor = it->second.right;
    } else {
      if ( it->second.left >= right_index ) {
        break;
      }
      intervals_to_insert.push_back( { cursor,
                                       it->second.left,
                                       { data.begin() + static_cast<int>( cursor - first_index ),
                                         data.begin() + static_cast<int>( it->second.left - first_index ) } } );
      cursor = it->second.right;
    }
  }

  if ( cursor < right_index ) {
    intervals_to_insert.push_back(
      { cursor, right_index, { data.begin() + static_cast<int>( cursor - first_index ), data.end() } } );
  }

  for ( const auto& interval_to_insert : intervals_to_insert ) {
    intervals_.emplace( interval_to_insert.left, interval_to_insert );
    count_bytes_pending_ += interval_to_insert.bytes.size();
  }

  ////////////////////////////////////

  vector<uint64_t> interval_lefts_pushed;
  for ( const auto& it : intervals_ ) {
    if ( it.second.left != first_not_reorganized_index_ ) {
      break;
    }

    output_.writer().push( it.second.bytes );
    first_not_reorganized_index_ += it.second.bytes.size();
    interval_lefts_pushed.push_back( it.second.left );
  }
  for ( const uint64_t& left_to_erase : interval_lefts_pushed ) {
    count_bytes_pending_ -= intervals_.at( left_to_erase ).bytes.size();
    intervals_.erase( left_to_erase );
  }
}

void Reassembler::insert( uint64_t first_index, const string& data, bool is_last_substring )
{
  innerInsert( first_index, data, is_last_substring );
  if ( last_index_.has_value() && first_not_reorganized_index_ == last_index_ ) {
    output_.writer().close();
  }
}

// How many bytes are stored in the Reassembler itself?
// This function is for testing only; don't add extra state to support it.
uint64_t Reassembler::count_bytes_pending() const
{
  return count_bytes_pending_;
}
