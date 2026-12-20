#include <boost/ut.hpp>
#include <chrono>
#include <fstream>
#include <limits>
#include <optional>
#include <pqrs/duktape.hpp>

int main() {
  using namespace boost::ut;
  using namespace boost::ut::literals;
  using namespace std::literals;

  "duktape_utility"_test = [] {
    // Context initialization must not consume the execution budget intended
    // for user JavaScript. Also verify that an unexpected timeout during
    // console setup becomes an exception instead of aborting the process.
    {
      auto context = pqrs::duktape::impl::create_context_with_limits();
      expect(context.heap_state->base.timeout.deadline_ns == 0);

      context.heap_state->base.timeout.deadline_ns = 1;
      try {
        pqrs::duktape::impl::setup_console(
            context.ctx.get(), *context.heap_state, context.log_messages);
        expect(false);
      } catch (pqrs::duktape::eval_error&) {
        expect(context.heap_state->base.timeout.timed_out == 1);
      }
    }

    // Duktape keeps a pointer to heap_state as callback data. Verify that the
    // pointer remains valid after the original eval_context has been moved and
    // destroyed.
    {
      std::optional<pqrs::duktape::impl::eval_context> moved_context;
      {
        auto context = pqrs::duktape::impl::create_context_with_limits();
        moved_context.emplace(std::move(context));
      }

      auto& context = *moved_context;
      pqrs::duktape::impl::start_execution_timeout(*context.heap_state);
      expect(duk_peval_string(context.ctx.get(), "1 + 1") == 0);
      expect(duk_get_int(context.ctx.get(), -1) == 2);
    }

    // Module initialization must report allocation failure rather than
    // invoking Duktape's fatal handler.
    {
      auto context = pqrs::duktape::impl::create_context_with_limits();
      auto path = std::filesystem::path(std::string(1024, 'x'));
      context.heap_state->base.memory_limit_bytes =
          context.heap_state->base.memory_used_bytes;
      try {
        pqrs::duktape::impl::setup_module_node(
            context.ctx.get(), path, *context.heap_state);
        expect(false);
      } catch (const pqrs::duktape::eval_error& error) {
        expect("javascript error: max memory exceeded"sv == error.what());
      }
    }

    // A large allocation request must not wrap the memory quota arithmetic.
    {
      pqrs::duktape::eval_heap_state state{};
      auto maximum = std::numeric_limits<decltype(state.base.memory_limit_bytes)>::max();
      state.base.memory_limit_bytes = maximum;
      state.base.memory_used_bytes = maximum - 1;
      expect(pqrs::duktape::impl::alloc(&state, 2) == nullptr);
      expect(state.base.memory_exceeded == 1);

      state.base.memory_used_bytes = maximum - 2;
      state.base.memory_exceeded = 0;
      auto ptr = pqrs::duktape::impl::alloc(&state, 1);
      expect(ptr != nullptr);
      if (ptr) {
        expect(pqrs::duktape::impl::realloc(&state, ptr, 3) == nullptr);
        expect(state.base.memory_exceeded == 1);
        pqrs::duktape::impl::free(&state, ptr);
      }
    }

    pqrs::duktape::eval_file_with_fs_access("data/valid.js");

    try {
      pqrs::duktape::eval_file_with_fs_access("data/does_not_exist.js");
      expect(false);
    } catch (const pqrs::duktape::eval_error& ex) {
      expect("javascript error: failed to read file: data/does_not_exist.js"sv ==
             ex.what());
    }

    try {
      pqrs::duktape::eval_file_with_fs_access("data/embedded_nul.js");
      expect(false);
    } catch (const pqrs::duktape::eval_error&) {
    }

    {
      auto path = std::filesystem::temp_directory_path() /
                  ("cpp-duktape-oversized-" +
                   std::to_string(std::chrono::steady_clock::now()
                                      .time_since_epoch()
                                      .count()) +
                   ".js");
      {
        std::ofstream stream(path, std::ios::binary);
        stream.seekp(pqrs::duktape::max_input_bytes);
        stream.put('x');
      }
      try {
        pqrs::duktape::eval_file_with_fs_access(path);
        expect(false);
      } catch (const pqrs::duktape::eval_error& ex) {
        expect("javascript error: input too large"sv == ex.what());
      }
      std::filesystem::remove(path);
    }

    try {
      pqrs::duktape::eval_file_with_fs_access("data/execution_timeout.js");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect("javascript error: execution timed out"sv == ex.what());
    }

    try {
      pqrs::duktape::eval_file_with_fs_access("data/syntax_error.js");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect(
          "javascript error: SyntaxError: parse error (line 2, end of input)"sv ==
          ex.what());
    }

    try {
      pqrs::duktape::eval_file_with_fs_access("data/reference_error.js");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect(
          "javascript error: ReferenceError: identifier 'console2' undefined"sv ==
          ex.what());
    }

    try {
      pqrs::duktape::eval_file_with_fs_access("data/module_not_found.js");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      auto data_directory = std::filesystem::canonical("data");

      auto expected_message =
          std::string("javascript error: TypeError: cannot find module: ") +
          (data_directory / "not_found.js").string();
      expect(std::string_view(expected_message) == ex.what());
    }

    {
      auto result = pqrs::duktape::eval_string_to_json(R"(
function main() {
  var obj = {};
  for (var i = 1; i <= 3; ++i) {
    console.log("i == " + i);
    obj['key' + i] = i;
  }

  console.log("generated");
  return obj;
}

main();
)");

      auto expected = R"(
{
  "key1":1,
  "key2":2,
  "key3":3
}
      )"_json;
      expect(expected == result.json);

      auto log_messages = "i == 1\n"
                          "i == 2\n"
                          "i == 3\n"
                          "generated"sv;

      expect(log_messages == result.log_messages);
    }

    // Disable console.log.
    {
      auto result = pqrs::duktape::eval_string_to_json(R"(
console.log("ignored");
({ description: "example" });
)",
                                                       false);

      expect(nlohmann::json::object({
                 {"description", "example"},
             }) == result.json);
      expect(result.log_messages.empty());
    }

    // Console output lives outside the interpreter heap and has its own quota.
    {
      auto result = pqrs::duktape::eval_string_to_json(
          "console.log(Array(1048577).join('x')); 1;");
      expect(result.json == 1);
      expect(result.log_messages.size() == 1024 * 1024);
    }
    for (const auto& code :
         {"console.log(Array(1048578).join('x')); 1;",
          "console.log(Array(1048577).join('x')); console.log('x'); 1;",
          "var s = Array(524289).join('x'); console.log(s, s); 1;",
          "var s = Array(1048577).join('x'); "
          "console.log({toString:function(){console.log(s);return 'x';}}); "
          "1;"}) {
      try {
        pqrs::duktape::eval_string_to_json(code);
        expect(false);
      } catch (const pqrs::duktape::eval_error& e) {
        expect(std::string(e.what()).contains(
            "console.log output limit exceeded"));
      }
    }
    {
      auto result = pqrs::duktape::eval_string_to_json(
          "console.log(Array(1048578).join('x')); 1;", false);
      expect(result.json == 1);
      expect(result.log_messages.empty());
    }

    // Unicode
    {
      auto result = pqrs::duktape::eval_string_to_json(R"(
console.log('✅🔥👍')
'✅🔥👍'
)");
      expect(nlohmann::json("✅🔥👍") == result.json);
      expect("✅🔥👍"sv == result.log_messages);
    }

    // CESU-8 conversion is bounded and tolerates malformed Duktape strings.
    {
      const std::string fire_cesu8("\xED\xA0\xBD\xED\xB4\xA5", 6);
      const std::string fire_utf8("\xF0\x9F\x94\xA5", 4);
      expect(fire_utf8 == pqrs::string::cesu8_to_utf8(fire_cesu8));
      expect(fire_utf8 == pqrs::string::cesu8_to_utf8(fire_utf8));

      const std::string truncated("\xF0\x9F", 2);
      expect("�"sv == pqrs::string::cesu8_to_utf8(truncated));

      const std::string unpaired_surrogate("\xED\xA0\xBD", 3);
      expect("�"sv == pqrs::string::cesu8_to_utf8(unpaired_surrogate));
    }

    try {
      std::string code = "1;";
      code += '\0';
      code += "throw new Error('tail');";
      pqrs::duktape::eval_string_to_json(code);
      expect(false);
    } catch (const pqrs::duktape::eval_error&) {
    }

    for (const auto& [code, message] :
         {std::pair{
              "var value = {}; value.self = value; value;",
              "javascript error: TypeError: cyclic input"},
          std::pair{
              "({toJSON:function(){throw new Error('conversion failed')}})",
              "javascript error: Error: conversion failed"}}) {
      try {
        pqrs::duktape::eval_string_to_json(code);
        expect(false);
      } catch (const pqrs::duktape::eval_error& error) {
        expect(std::string_view(message) == error.what());
      }
    }

    // Return value that cannot be converted to JSON.
    {
      auto result = pqrs::duktape::eval_string_to_json("undefined");
      expect(nlohmann::json() == result.json);
    }

    try {
      pqrs::duktape::eval_string_to_json("[");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect(
          "javascript error: SyntaxError: parse error (line 1, end of input)"sv ==
          ex.what());
    }

    try {
      pqrs::duktape::eval_string_to_json(R"(while (true) {})");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect("javascript error: execution timed out"sv == ex.what());
    }

    try {
      pqrs::duktape::eval_string_to_json(R"(
var a = [];
var i = 0;
while (true) {
  a.push('xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx');
  i += 1;
}
)");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect("javascript error: max memory exceeded"sv == ex.what());
    }

    try {
      pqrs::duktape::eval_string_to_json(R"(
function recurse(n) {
  if (n === 0) {
    return 0;
  }
  return 1 + recurse(n - 1);
}

recurse(2000);
)");
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect("javascript error: RangeError: callstack limit"sv == ex.what());
    }

    try {
      std::string large_input(1024 * 1024 + 1, 'x');
      pqrs::duktape::eval_string_to_json(large_input);
      expect(false);
    } catch (pqrs::duktape::eval_error& ex) {
      expect("javascript error: input too large"sv == ex.what());
    }
  };

  return 0;
}
