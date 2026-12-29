#!/usr/bin/env bash
#
# run_game.sh — Levanta el server de Worms y N clientes (1 host + los que se unen),
# respondiendo automáticamente los prompts de cada cliente.
#
# Ejemplos:
#   ./run_game.sh                  # 2 jugadores, mundo 3
#   ./run_game.sh -p 3 -w 1 -d     # 3 jugadores, mundo 1, clientes con DEBUG=true
#   ./run_game.sh -t               # además abre una terminal por cada log
#
# Logs: logs/server.log, logs/client_0.log (host), logs/client_1.log, ...

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

PLAYERS=2
WORLD=3
PORT=9000
BUILD_DIR="$SCRIPT_DIR/build"
LOG_DIR="$SCRIPT_DIR/logs"
DEBUG_MODE=false
OPEN_TERMINALS=false

log() { echo "[run_game] $*"; }
die() { echo "[run_game] ERROR: $*" >&2; exit 1; }

usage() {
  cat <<EOF
Uso: $0 [opciones]
  -p N    cantidad de jugadores, incluido el host   (default: $PLAYERS)
  -w N    numero de escenario a elegir              (default: $WORLD)
  -P N    puerto del server                         (default: $PORT)
  -b DIR  carpeta con los binarios client y server  (default: $BUILD_DIR)
  -d      ejecutar los clientes con DEBUG=true
  -t      abrir una terminal (gnome-terminal) por cada log
  -h      mostrar esta ayuda
EOF
}

while getopts "p:w:P:b:dth" opt; do
  case $opt in
    p) PLAYERS=$OPTARG ;;
    w) WORLD=$OPTARG ;;
    P) PORT=$OPTARG ;;
    b) BUILD_DIR=$OPTARG ;;
    d) DEBUG_MODE=true ;;
    t) OPEN_TERMINALS=true ;;
    h) usage; exit 0 ;;
    *) usage; exit 1 ;;
  esac
done

[[ $PLAYERS =~ ^[1-9][0-9]*$ ]] || die "-p debe ser un entero >= 1"
[[ $WORLD =~ ^[0-9]+$ ]]        || die "-w debe ser un entero"
[[ $PORT =~ ^[0-9]+$ ]]         || die "-P debe ser un entero"

SERVER_BIN="$BUILD_DIR/server"
CLIENT_BIN="$BUILD_DIR/client"
[[ -x $SERVER_BIN ]] || die "no encuentro $SERVER_BIN (¿compilaste?)"
[[ -x $CLIENT_BIN ]] || die "no encuentro $CLIENT_BIN (¿compilaste?)"
command -v stdbuf >/dev/null 2>&1 || die "falta 'stdbuf' (paquete coreutils)"

mkdir -p "$LOG_DIR"
TMP_DIR="$(mktemp -d)"

declare -a PIDS=()       # pids de los clientes
declare -a FDS=()        # fds de los stdin (FIFOs) de cada proceso
declare -a LOG_FILES=()
SERVER_PID=""
START_FD=""
START_PID=""

cleanup() {
  trap - EXIT
  echo
  log "Cerrando procesos..."
  local pid fd
  for pid in "${PIDS[@]}"; do kill "$pid" 2>/dev/null; done
  [[ -n $SERVER_PID ]] && kill "$SERVER_PID" 2>/dev/null
  for fd in "${FDS[@]}"; do eval "exec $fd>&-"; done
  rm -rf "$TMP_DIR"
}
trap cleanup EXIT
trap 'exit 130' INT TERM

# start_proc NOMBRE CMD...
# Lanza CMD con el stdin conectado a un FIFO (que mantenemos abierto, así el proceso
# nunca ve EOF) y stdout/stderr a logs/NOMBRE.log con buffer por línea.
# Deja el fd del stdin en START_FD y el pid en START_PID.
start_proc() {
  local name=$1; shift
  local fifo="$TMP_DIR/$name.in"
  mkfifo "$fifo"
  exec {START_FD}<>"$fifo"
  stdbuf -oL -eL "$@" <&"$START_FD" >"$LOG_DIR/$name.log" 2>&1 &
  START_PID=$!
  FDS+=("$START_FD")
}

# send FD LINEA — escribe una línea en el stdin del proceso
send() {
  local fd=$1; shift
  printf '%s\n' "$*" >&"$fd"
}

# wait_for_log ARCHIVO REGEX [TIMEOUT_SEG]
wait_for_log() {
  local file=$1 regex=$2 timeout=${3:-15} i
  for ((i = 0; i < timeout * 10; i++)); do
    grep -qE "$regex" "$file" 2>/dev/null && return 0
    sleep 0.1
  done
  return 1
}

wait_for_port() {
  local i
  if ! command -v ss >/dev/null 2>&1; then
    sleep 1
    return 0
  fi
  for ((i = 0; i < 50; i++)); do
    ss -ltn 2>/dev/null | grep -q ":$PORT " && return 0
    sleep 0.1
  done
  return 1
}

open_log_views() {
  if ! command -v gnome-terminal >/dev/null 2>&1; then
    log "gnome-terminal no está instalado; seguí los logs con: tail -f $LOG_DIR/*.log"
    return
  fi
  local mode="--window" f title
  for f in "${LOG_FILES[@]}"; do
    title="$(basename "$f" .log)"
    gnome-terminal "$mode" --title="$title" -- tail -n +1 -f "$f" >/dev/null 2>&1
    mode="--tab"
  done
}

# --- Preparación de logs -------------------------------------------------------------
rm -f "$LOG_DIR"/server.log "$LOG_DIR"/client_*.log
LOG_FILES+=("$LOG_DIR/server.log")
for ((i = 0; i < PLAYERS; i++)); do LOG_FILES+=("$LOG_DIR/client_$i.log"); done
touch "${LOG_FILES[@]}"

$OPEN_TERMINALS && open_log_views

# DEBUG: si está desactivado se des-setea la variable (no se pasa DEBUG=false)
client_env=(env)
if $DEBUG_MODE; then client_env+=(DEBUG=true); else client_env+=(-u DEBUG); fi

# --- 1) Server -----------------------------------------------------------------------
log "Iniciando server en el puerto $PORT..."
start_proc server "$SERVER_BIN" "$PORT"
SERVER_PID=$START_PID
wait_for_port || die "el server no abrió el puerto $PORT (mirá $LOG_DIR/server.log)"

# --- 2) Host: crea la partida --------------------------------------------------------
log "Iniciando host (client_0): crea partida con el escenario $WORLD..."
start_proc client_0 "${client_env[@]}" "$CLIENT_BIN" localhost "$PORT"
HOST_FD=$START_FD
PIDS+=("$START_PID")

sleep 0.5
send "$HOST_FD" c
wait_for_log "$LOG_DIR/client_0.log" "Tu player_id es" \
  || die "el host no recibió su player_id (mirá $LOG_DIR/client_0.log)"
send "$HOST_FD" "$WORLD"
wait_for_log "$LOG_DIR/client_0.log" "GAME ID: [0-9]+" \
  || die "no apareció el GAME ID (¿escenario $WORLD inválido? mirá $LOG_DIR/client_0.log)"

GAME_ID="$(grep -oE 'GAME ID: [0-9]+' "$LOG_DIR/client_0.log" | head -1 | grep -oE '[0-9]+')"
log "Partida creada con GAME ID $GAME_ID"

# --- 3) Resto de los jugadores: se unen de a uno (así los player_id salen en orden) ---
for ((i = 1; i < PLAYERS; i++)); do
  log "Iniciando client_$i: se une a la partida $GAME_ID..."
  start_proc "client_$i" "${client_env[@]}" "$CLIENT_BIN" localhost "$PORT"
  PIDS+=("$START_PID")
  sleep 0.5
  send "$START_FD" j
  sleep 0.3
  send "$START_FD" "$GAME_ID"
  wait_for_log "$LOG_DIR/client_$i.log" "Tu player_id es" \
    || die "client_$i no pudo unirse (mirá $LOG_DIR/client_$i.log)"
done

# --- 4) El host empieza la partida ---------------------------------------------------
sleep 0.5
log "Todos conectados ($PLAYERS jugador/es). Empezando la partida..."
send "$HOST_FD" s

log "En marcha. Ctrl+C para cerrar todo. Logs en $LOG_DIR"
wait "${PIDS[@]}"
log "Todos los clientes terminaron."
