#!/bin/bash
set -e

cd "$(dirname "$0")"

[[ -d gamegen ]] && {
  echo 'already cloned.'
  exit 0
}

git clone ssh://git@github.com/revolution-now/gamegen