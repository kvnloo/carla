// Copyright (c) 2026 Computer Vision Center (CVC) at the Universitat Autonoma
// de Barcelona (UAB).
//
// This work is licensed under the terms of the MIT license.
// For a copy, see <https://opensource.org/licenses/MIT>.

#pragma once

#include "carla/Debug.h"
#include "carla/Exception.h"
#include "carla/geom/BoundingBox.h"
#include "carla/rpc/ActorDescription.h"
#include "carla/rpc/ActorId.h"
#include "carla/streaming/Token.h"

#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace carla {
namespace rpc {

  class Actor {
  public:

    Actor() = default;

    ActorId id = 0u;

    ActorId parent_id = 0u;

    ActorDescription description;

    geom::BoundingBox bounding_box;

    std::vector<uint8_t> semantic_tags;

    /// @todo This is only used by sensors actually.
    /// @name Sensor functionality
    /// @{

    std::vector<unsigned char> stream_token;

    bool HasAStream() const {
      return stream_token.size() == sizeof(streaming::Token::data);
    }

    streaming::Token GetStreamToken() const {
      if (!HasAStream()) {
        throw_exception(std::invalid_argument(
            "invalid actor stream token: expected " +
            std::to_string(sizeof(streaming::Token::data)) + " bytes, got " +
            std::to_string(stream_token.size())));
      }
      streaming::Token token;
      std::memcpy(&token.data[0u], stream_token.data(), stream_token.size());
      return token;
    }

    /// @}

    /// Server frame counter when a spawn call created this actor: snapshots up
    /// to and including this frame predate it. 0 when the actor did not come
    /// from a spawn call, or from a server that does not report it. Last in the
    /// array so that either side reads the other's older layout.
    uint64_t spawn_frame = 0u;

    MSGPACK_DEFINE_ARRAY(id, parent_id, description, bounding_box, semantic_tags, stream_token, spawn_frame);
  };

} // namespace rpc
} // namespace carla
