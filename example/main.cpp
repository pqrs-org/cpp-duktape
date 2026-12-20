#include <iostream>
#include <pqrs/duktape.hpp>

int main() {
  try {
    auto result = pqrs::duktape::eval_string_to_json(R"(
console.log("evaluating JavaScript");
({answer: 42});
)");
    std::cout << result.log_messages << "\n";
    std::cout << result.json.dump(2) << "\n";

    std::cout << pqrs::duktape::eval_file_with_fs_access("main.js") << "\n";
  } catch (const pqrs::duktape::eval_error& error) {
    std::cerr << error.what() << "\n";
    return 1;
  }
}
