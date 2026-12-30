#!/usr/bin/env bash

set -eu

SWITCH=lama-vm

if [[ ! -f "${OPAMROOT:-$HOME/.opam}/config" ]]; then
    opam init --bare --disable-sandboxing -y
fi

if ! opam switch list --short | grep -Fxq "$SWITCH"; then
    opam switch create "$SWITCH" ocaml-base-compiler.4.14.2
fi

export OPAMSWITCH="$SWITCH"

opam install -y 'dune>=3.3'

if [[ -f /.dockerenv ]]; then
    opam install -y --no-depexts not-ocamlfind
fi

cd third_party/Lama
opam install . --deps-only -y