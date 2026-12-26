#!/bin/sh
git config --local core.hooksPath hooks
chmod +x hooks/pre-commit
