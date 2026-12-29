#!/bin/bash

# Función para ejecutar cpplint
run_cpplint() {
  local path=$1
  cpplint --filter=-legal/copyright,-build/header_guard,-whitespace/line_length,-build/include_subdir,-build/include_order,-build/c++11 --recursive "$path"
}

# Función para ejecutar cppcheck
run_cppcheck() {
  local path=$1
  cppcheck "$path" \
  --enable=warning,performance,portability,style \
  -isrc/common/lib \
  -ilevel_editor \
  --suppress=missingIncludeSystem \
  --suppress=missingInclude \
  --inline-suppr \
  --force
}

# Función para ejecutar clang-format
run_clang_format() {
  local path=$1
  ./clang-format-all "$path"
}

# Ejecutar todos los hooks en orden y detenerse ante el primer error.
run_all_hooks() {
  local path=$1

  echo "==> clang-format: $path"
  run_clang_format "$path" || return $?

  echo "==> cpplint: $path"
  run_cpplint "$path" || return $?

  echo "==> cppcheck: $path"
  run_cppcheck "$path"
}

# Mostrar ayuda
show_help() {
  echo "Uso: $0 <hook|alias> <path>"
  echo "Hooks disponibles:"
  echo "  all <dir>          Ejecuta clang-format, cpplint y cppcheck en ese orden"
  echo "  clang-format <dir> Ejecuta clang-format"
  echo "  cpplint <path>     Ejecuta cpplint"
  echo "  cppcheck <path>   Ejecuta cppcheck"
  echo "Aliases:"
  echo "  fmt   = clang-format"
  echo "  lint  = cpplint"
  echo "  check = cppcheck"
  echo "Nota: all y clang-format requieren un directorio."
}

# Validar argumentos
if [ "$#" -lt 2 ]; then
  show_help
  exit 1
fi

hook=$1
path=$2

case $hook in
  all)
    run_all_hooks "$path"
    ;;
  cpplint|lint)
    run_cpplint "$path"
    ;;
  cppcheck|check)
    run_cppcheck "$path"
    ;;
  clang-format|fmt)
    run_clang_format "$path"
    ;;
  *)
    echo "Hook desconocido: $hook"
    show_help
    exit 1
    ;;
esac