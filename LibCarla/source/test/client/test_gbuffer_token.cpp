// Copyright (c) 2026 Computer Vision Center (CVC) at the Universitat Autonoma
// de Barcelona (UAB).
//
// This work is licensed under the terms of the MIT license.
// For a copy, see <https://opensource.org/licenses/MIT>.

#include "test.h"

#include <carla/MsgPackAdaptors.h>
#include <carla/client/detail/Client.h>
#include <carla/rpc/Actor.h>
#include <carla/rpc/Response.h>
#include <carla/rpc/Server.h>
#include <carla/streaming/Token.h>

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <vector>

using carla::client::detail::Client;

namespace {

  constexpr size_t TokenSize = sizeof(carla::streaming::Token::data);

  constexpr uint16_t Port = (TESTING_PORT != 0u ? TESTING_PORT : 2017u);

  /// Serve `get_gbuffer_token` with a payload of `payload_size` bytes, as a
  /// server (or anything impersonating one) is free to, and run `test` against
  /// a client connected to it.
  void WithGBufferTokenServer(
      size_t payload_size,
      const std::function<void(Client &)> &test) {
    carla::rpc::Server server(Port);
    server.BindAsync(
        "get_gbuffer_token",
        [payload_size](uint32_t /*actor_id*/, uint32_t /*gbuffer_id*/)
            -> carla::rpc::Response<std::vector<unsigned char>> {
          return std::vector<unsigned char>(payload_size, 0xAB);
        });
    server.AsyncRun(1u);
    Client client("127.0.0.1", Port);
    test(client);
  }

  void Subscribe(Client &client) {
    client.SubscribeToGBuffer(1u, 0u, [](carla::Buffer) {});
  }

  void UnSubscribe(Client &client) {
    client.UnSubscribeFromGBuffer(1u, 0u);
  }

} // namespace

TEST(gbuffer_token, oversized_token_is_rejected) {
  for (const size_t size :
       std::vector<size_t>{TokenSize + 1u, 2u * TokenSize, 4096u}) {
    WithGBufferTokenServer(size, [](Client &client) {
      EXPECT_THROW(Subscribe(client), std::invalid_argument);
      EXPECT_THROW(UnSubscribe(client), std::invalid_argument);
    });
  }
}

TEST(gbuffer_token, undersized_token_is_rejected) {
  for (const size_t size : std::vector<size_t>{0u, TokenSize - 1u}) {
    WithGBufferTokenServer(size, [](Client &client) {
      EXPECT_THROW(Subscribe(client), std::invalid_argument);
      EXPECT_THROW(UnSubscribe(client), std::invalid_argument);
    });
  }
}

TEST(gbuffer_token, exact_size_token_is_accepted) {
  WithGBufferTokenServer(TokenSize, [](Client &client) {
    EXPECT_NO_THROW(UnSubscribe(client));
  });
}

TEST(gbuffer_token, actor_stream_token_of_wrong_size_is_rejected) {
  carla::rpc::Actor actor;
  for (const size_t size :
       std::vector<size_t>{0u, TokenSize - 1u, TokenSize + 1u, 4096u}) {
    actor.stream_token.assign(size, 0xAB);
    EXPECT_FALSE(actor.HasAStream());
    EXPECT_THROW(actor.GetStreamToken(), std::invalid_argument);
  }
  actor.stream_token.assign(TokenSize, 0xAB);
  EXPECT_TRUE(actor.HasAStream());
  EXPECT_NO_THROW(actor.GetStreamToken());
}
