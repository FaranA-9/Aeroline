// Rebuild the C++ WebAssembly backend after editing backend/*.cpp.
// The compiler is optional: npm install --no-save @yowasp/clang@22.0.0-git20695-13
// Then run: npm run build:wasm
// Netlify does not need the compiler, since the generated .wasm is committed.
import { readFile, writeFile } from "node:fs/promises";
import { runClang } from "@yowasp/clang";

// All ten task files share the two database modules. No console main() in WASM.
// Keep this list aligned with the source files in backend/.
const sources = [
  "flight_database.cpp",
  "reservation_database.cpp",
  "task01_list_cities.cpp",
  "task02_departures.cpp",
  "task03_arrivals.cpp",
  "task04_reachable_cities.cpp",
  "task05_shortest_path.cpp",
  "task06_find_route.cpp",
  "task07_make_reservation.cpp",
  "task08_print_schedule.cpp",
  "task09_delete_reservation.cpp",
  "task10_print_passengers.cpp",
  "webassembly_bridge.cpp",
];
const files = {};
for (const name of ["airline_database.h", "console_input.h", ...sources]) {
  files[name] = await readFile(new URL("../backend/" + name, import.meta.url), "utf8");
}
// The virtual compiler receives one entry file that includes the listed modules.
// The native Makefile instead compiles these same C++ files as separate units.
files["web.cpp"] = sources.map(name => '#include "' + name + '"').join("\n");

// C++17 is the target language version; -O2 optimizes the generated binary.
// The reactor model exports callable functions instead of running a console main().
// Export only the two bridge functions that JavaScript calls.
const result = await runClang(
  [
    "clang++",
    "-std=c++17",
    "-O2",
    "-fno-exceptions",
    "-mexec-model=reactor",
    "-Wl,--export=web_input",
    "-Wl,--export=web_call",
    "web.cpp",
    "-o",
    "airline.wasm",
  ],
  files,
);
// Save into public/ so Vite copies the binary to the deployment folder.
await writeFile(
  new URL("../public/airline.wasm", import.meta.url),
  result["airline.wasm"],
);
console.log("C++ compiled to public/airline.wasm");
