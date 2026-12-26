#include "neurogrid/neurogrid.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace neurogrid;
#if defined(_WIN32)
constexpr const char* platform_name = "windows";
#elif defined(__APPLE__)
constexpr const char* platform_name = "macos";
#elif defined(__linux__)
constexpr const char* platform_name = "linux";
#else
constexpr const char* platform_name = "other";
#endif
void help();
std::string json_escape(const std::string& input) {
  std::string out;
  for (const char ch : input) {
    if (ch == '\\' || ch == '"') { out.push_back('\\'); out.push_back(ch); }
    else if (ch == '\n') out += "\\n";
    else if (ch == '\r') out += "\\r";
    else out.push_back(ch);
  }
  return out;
}
std::string csv_escape(const std::string& input) {
  if (input.find_first_of(",\"\r\n") == std::string::npos) return input;
  std::string out = "\"";
  for (const char ch : input) { if (ch == '\"') out.push_back('\"'); out.push_back(ch); }
  out.push_back('\"');
  return out;
}
void command_help(const std::string& command) {
  if (command == "benchmark")
    std::cout << "Usage: neurogrid benchmark [--controller all|fixed|max-pressure] [--scenario morning-peak] [--seeds N] [--ticks N] [--seed-start N] [--output STEM]\n";
  else if (command == "route")
    std::cout << "Usage: neurogrid route [--start ID] [--goal ID] [--algorithm dijkstra|astar] [--emergency] [--json]\n";
  else if (command == "network")
    std::cout << "Usage: neurogrid network generate [--rows N] [--columns N] [--seed N] [--format json|csv] [--output FILE]\n";
  else if (command == "dispatch")
    std::cout << "Usage: neurogrid dispatch [--from ID] [--to ID] [--algorithm dijkstra|astar] [--json]\n";
  else if (command == "simulate" || command == "demo")
    std::cout << "Usage: neurogrid " << command << " [--scenario balanced|morning-peak] [--controller fixed|max-pressure] [--ticks N] [--seed N] [--format json|csv] [--output FILE]\n";
  else help();
}
void help() {
  std::cout << "NEUROGRID " << "0.1.0" << "\n"
            << "Usage: neurogrid <command> [options]\n\n"
            << "Commands:\n"
            << "  network    Generate a deterministic grid network\n"
            << "  route      Plan a route on the built-in 3x3 network\n"
            << "  simulate   Run a deterministic single-intersection simulation\n"
            << "  benchmark  Run headless seed sweeps and export CSV and JSON\n"
            << "  demo       Write a sample simulation result as JSON\n"
            << "  --help     Show this help\n";
}
long long integer_arg(const std::vector<std::string>& args, std::size_t& i, const std::string& name) {
  if (i + 1 >= args.size()) throw std::invalid_argument("missing value for " + name);
  try { std::size_t used = 0; const auto value = std::stoll(args[++i], &used); if (used != args[i].size()) throw std::invalid_argument("bad"); return value; }
  catch (...) { throw std::invalid_argument("invalid integer for " + name); }
}
int int_arg(const std::vector<std::string>& args, std::size_t& i, const std::string& name) {
  const long long value = integer_arg(args, i, name);
  if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
    throw std::invalid_argument("value for " + name + " is outside the 32-bit integer range");
  return static_cast<int>(value);
}
std::string string_arg(const std::vector<std::string>& args, std::size_t& i, const std::string& name) {
  if (i + 1 >= args.size()) throw std::invalid_argument("missing value for " + name);
  return args[++i];
}
void result_json(const neurogrid::SimulationResult& result, std::ostream& out) {
  out << "{\"schema_version\":1,\"software_version\":\"0.1.0\",\"seed\":" << result.seed
      << ",\"scenario\":\"" << scenario_name(result.scenario) << "\",\"ticks\":" << result.ticks << ",\"arrivals\":" << result.arrivals
      << ",\"served\":" << result.served << ",\"queue_delay\":" << result.queue_delay
      << ",\"mean_queue_delay\":" << result.mean_queue_delay() << ",\"decisions\":[";
  for (std::size_t i = 0; i < result.phase_decisions.size(); ++i) out << (i ? "," : "") << result.phase_decisions[i];
  out << "],\"final_queues\":{";
  bool first = true;
  for (const auto& [id, queue] : result.final_queues) { out << (first ? "" : ",") << '\"' << id << "\":" << queue; first = false; }
  out << "}}\n";
}
int route_command(const std::vector<std::string>& args, bool emergency_default = false) {
  int start = 0, goal = 8; bool emergency = emergency_default, json = false;
  RouteAlgorithm algorithm = RouteAlgorithm::Dijkstra;
  for (std::size_t i = 0; i < args.size(); ++i) {
    if (args[i] == "--start" || args[i] == "--from") start = int_arg(args, i, args[i]);
    else if (args[i] == "--goal" || args[i] == "--to") goal = int_arg(args, i, args[i]);
    else if (args[i] == "--algorithm") { const auto value = string_arg(args, i, args[i]); if (value == "astar") algorithm = RouteAlgorithm::AStar; else if (value != "dijkstra") throw std::invalid_argument("algorithm must be dijkstra or astar"); }
    else if (args[i] == "--emergency") emergency = true;
    else if (args[i] == "--json") json = true;
    else throw std::invalid_argument("unknown route option: " + args[i]);
  }
  const auto result = shortest_path(sample_network(), start, goal, algorithm, emergency);
  if (json) {
    std::cout << "{\"found\":" << (result.found ? "true" : "false") << ",\"travel_time\":" << result.travel_time << ",\"expanded\":" << result.expanded << ",\"path\":[";
    for (std::size_t i = 0; i < result.nodes.size(); ++i) std::cout << (i ? "," : "") << result.nodes[i];
    std::cout << "]}\n";
  } else {
    std::cout << "route time=" << result.travel_time << " expanded=" << result.expanded << " path=";
    for (std::size_t i = 0; i < result.nodes.size(); ++i) std::cout << (i ? "->" : "") << result.nodes[i];
    std::cout << '\n';
  }
  return result.found ? 0 : 2;
}
int network_generate_command(const std::vector<std::string>& args) {
  int rows = 3, columns = 3;
  long long seed = 42;
  std::string format = "json", output;
  for (std::size_t i = 0; i < args.size(); ++i) {
    if (args[i] == "--rows") rows = int_arg(args, i, args[i]);
    else if (args[i] == "--columns") columns = int_arg(args, i, args[i]);
    else if (args[i] == "--seed") seed = integer_arg(args, i, args[i]);
    else if (args[i] == "--format") format = string_arg(args, i, args[i]);
    else if (args[i] == "--output") output = string_arg(args, i, args[i]);
    else throw std::invalid_argument("unknown network option: " + args[i]);
  }
  if (seed < 0) throw std::invalid_argument("seed must be nonnegative");
  if (format != "json" && format != "csv") throw std::invalid_argument("format must be json or csv");
  const Network network = grid_network(rows, columns, static_cast<std::uint64_t>(seed));
  std::ofstream file;
  std::ostream* out = &std::cout;
  if (!output.empty()) {
    const std::filesystem::path path(output);
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
    file.open(path);
    if (!file) throw std::runtime_error("cannot open output file");
    out = &file;
  }
  if (format == "csv") {
    *out << "from,to,travel_time\n";
    for (const auto& [id, node] : network.nodes()) {
      (void)node;
      for (const auto& edge : network.outgoing(id)) *out << edge.from << ',' << edge.to << ',' << edge.travel_time << '\n';
    }
  } else {
    *out << "{\"schema_version\":1,\"seed\":" << seed << ",\"rows\":" << rows << ",\"columns\":" << columns << ",\"nodes\":[";
    bool first = true;
    for (const auto& [id, node] : network.nodes()) {
      *out << (first ? "" : ",") << "{\"id\":" << id << ",\"x\":" << node.x << ",\"y\":" << node.y << '}';
      first = false;
    }
    *out << "],\"edges\":[";
    first = true;
    for (const auto& [id, node] : network.nodes()) {
      (void)node;
      for (const auto& edge : network.outgoing(id)) {
        *out << (first ? "" : ",") << "{\"from\":" << edge.from << ",\"to\":" << edge.to << ",\"travel_time\":" << edge.travel_time << '}';
        first = false;
      }
    }
    *out << "]}\n";
  }
  return *out ? 0 : 2;
}
int simulation_command(const std::vector<std::string>& args, bool demo) {
  Controller controller = Controller::FixedTime;
  Scenario scenario = Scenario::Balanced;
  long long ticks = 500, seed = 42; std::string format = "json", output;
  for (std::size_t i = 0; i < args.size(); ++i) {
    if (args[i] == "--controller") controller = parse_controller(string_arg(args, i, args[i]));
    else if (args[i] == "--scenario") scenario = parse_scenario(string_arg(args, i, args[i]));
    else if (args[i] == "--ticks") ticks = integer_arg(args, i, args[i]);
    else if (args[i] == "--seed") seed = integer_arg(args, i, args[i]);
    else if (args[i] == "--format") format = string_arg(args, i, args[i]);
    else if (args[i] == "--output") output = string_arg(args, i, args[i]);
    else throw std::invalid_argument("unknown simulation option: " + args[i]);
  }
  if (ticks < 0 || seed < 0) throw std::invalid_argument("ticks and seed must be nonnegative");
  if (format != "json" && format != "csv") throw std::invalid_argument("format must be json or csv");
  const auto result = simulate(four_way_intersection(), controller, ticks,
                               static_cast<std::uint64_t>(seed), scenario);
  std::ofstream file;
  std::ostream* out = &std::cout;
  if (!output.empty()) {
    const std::filesystem::path path(output);
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
    file.open(path);
    if (!file) throw std::runtime_error("cannot open output file");
    out = &file;
  }
  if (format == "json") result_json(result, *out);
  else { *out << "software_version,scenario,controller,seed,ticks,arrivals,served,queue_delay,mean_queue_delay\n0.1.0," << scenario_name(scenario) << ',' << controller_name(controller) << ',' << result.seed << ',' << result.ticks << ',' << result.arrivals << ',' << result.served << ',' << result.queue_delay << ',' << result.mean_queue_delay() << '\n'; }
  (void)demo;
  return 0;
}
int benchmark_command(const std::vector<std::string>& args) {
  std::string controller_arg = "all", scenario_arg = "morning-peak", stem = "neurogrid-benchmark";
  long long seeds = 30, ticks = 1000, seed_start = 1;
  for (std::size_t i = 0; i < args.size(); ++i) {
    if (args[i] == "--controller") controller_arg = string_arg(args, i, args[i]);
    else if (args[i] == "--scenario") scenario_arg = string_arg(args, i, args[i]);
    else if (args[i] == "--seeds") seeds = integer_arg(args, i, args[i]);
    else if (args[i] == "--ticks") ticks = integer_arg(args, i, args[i]);
    else if (args[i] == "--seed-start") seed_start = integer_arg(args, i, args[i]);
    else if (args[i] == "--output") stem = string_arg(args, i, args[i]);
    else throw std::invalid_argument("unknown benchmark option: " + args[i]);
  }
  if (seeds <= 0 || seeds > 1000000 || ticks < 0 || seed_start < 0 ||
      seed_start > std::numeric_limits<long long>::max() - (seeds - 1))
    throw std::invalid_argument("seeds must be in [1, 1000000] and ticks and seed-start must be nonnegative and representable");
  const Scenario scenario = parse_scenario(scenario_arg);
  const std::string scenario_text = scenario_name(scenario);
  std::vector<Controller> controllers;
  if (controller_arg == "all") controllers = {Controller::FixedTime, Controller::MaxPressure};
  else controllers = {parse_controller(controller_arg)};
  const std::filesystem::path base(stem);
  if (!base.parent_path().empty()) std::filesystem::create_directories(base.parent_path());
  std::ofstream csv(stem + ".csv"), json(stem + ".json");
  if (!csv || !json) throw std::runtime_error("cannot create benchmark output files");
  csv << "schema_version,software_version,platform,compiler,build_config,scenario,controller,seed,ticks,arrivals,served,queue_delay,elapsed_us,estimated_bytes,status,error\n";
  json << "{\"schema_version\":1,\"software_version\":\"0.1.0\",\"platform\":\"" << platform_name
       << "\",\"compiler\":\"" << NEUROGRID_COMPILER_ID << ' ' << NEUROGRID_COMPILER_VERSION
       << "\",\"build_config\":\"" << NEUROGRID_BUILD_CONFIG << "\",\"scenario\":\"" << scenario_text << "\",\"configuration\":{\"ticks\":" << ticks
       << ",\"seed_start\":" << seed_start << ",\"seeds\":" << seeds << "},\"runs\":[";
  bool first = true;
  for (const auto controller : controllers) for (long long offset = 0; offset < seeds; ++offset) {
    const auto seed = static_cast<std::uint64_t>(seed_start + offset);
    const auto begin = std::chrono::steady_clock::now();
    try {
      const auto result = simulate(four_way_intersection(), controller, ticks, seed, scenario);
      const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count();
      const std::size_t estimate = sizeof(result) + result.phase_decisions.capacity() * sizeof(int) + result.final_queues.size() * (sizeof(int) * 2);
      csv << "1,0.1.0," << platform_name << ',' << NEUROGRID_COMPILER_ID << ' ' << NEUROGRID_COMPILER_VERSION << ',' << NEUROGRID_BUILD_CONFIG << ',' << scenario_text << ',' << controller_name(controller) << ',' << seed << ',' << ticks << ',' << result.arrivals << ',' << result.served << ',' << result.queue_delay << ',' << elapsed << ',' << estimate << ",ok,\n";
      json << (first ? "" : ",") << "{\"controller\":\"" << controller_name(controller) << "\",\"seed\":" << seed << ",\"ticks\":" << ticks << ",\"arrivals\":" << result.arrivals << ",\"served\":" << result.served << ",\"queue_delay\":" << result.queue_delay << ",\"elapsed_us\":" << elapsed << ",\"estimated_bytes\":" << estimate << ",\"status\":\"ok\"}";
      first = false;
    } catch (const std::exception& error) {
      csv << "1,0.1.0," << platform_name << ',' << NEUROGRID_COMPILER_ID << ' ' << NEUROGRID_COMPILER_VERSION << ',' << NEUROGRID_BUILD_CONFIG << ',' << scenario_text << ',' << controller_name(controller) << ',' << seed << ',' << ticks << ",0,0,0,0,0,failed," << csv_escape(error.what()) << '\n';
      json << (first ? "" : ",") << "{\"controller\":\"" << controller_name(controller) << "\",\"seed\":" << seed << ",\"status\":\"failed\",\"error\":\"" << json_escape(error.what()) << "\"}";
      first = false;
    }
  }
  json << "]}\n";
  csv.flush(); json.flush();
  if (!csv || !json) throw std::runtime_error("failed while writing benchmark output files");
  std::cout << "wrote " << stem << ".csv and " << stem << ".json\n";
  return 0;
}
}

int main(int argc, char** argv) {
  try {
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") { help(); return 0; }
    const std::string command = argv[1];
    std::vector<std::string> args;
    for (int i = 2; i < argc; ++i) args.emplace_back(argv[i]);
    if (args.size() == 1 && (args.front() == "--help" || args.front() == "-h")) { command_help(command); return 0; }
    if (command == "route") return route_command(args);
    if (command == "dispatch") return route_command(args, true);
    if (command == "network") {
      if (args.empty()) throw std::invalid_argument("expected network subcommand 'generate'");
      if (args.front() == "--help" || args.front() == "-h") { command_help(command); return 0; }
      if (args.front() != "generate") throw std::invalid_argument("unknown network subcommand: " + args.front());
      std::vector<std::string> options(args.begin() + 1, args.end());
      if (options.size() == 1 && (options.front() == "--help" || options.front() == "-h")) { command_help(command); return 0; }
      return network_generate_command(options);
    }
    if (command == "simulate") return simulation_command(args, false);
    if (command == "benchmark") return benchmark_command(args);
    if (command == "demo") return simulation_command(args, true);
    throw std::invalid_argument("unknown command: " + command);
  } catch (const std::exception& error) {
    std::cerr << "neurogrid: " << error.what() << "\nUse 'neurogrid --help' for usage.\n";
    return 2;
  }
}
