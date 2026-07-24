TOOLS ?= /usr/local/bin

CSV ?= /root/users/data.csv
OUT_DIR ?= $(patsubst %/,%,$(dir $(CSV)))
COMPUTE_NODES ?= cpu01,cpu02,cpu03,cpu04,cpu05,gpu01,gpu02

PERSON_CODES_LOG ?= $(OUT_DIR)/person_codes.log
LOCAL_ADD_LOG ?= $(OUT_DIR)/local_add.log
SYNCHRONIZATION_LOG ?= $(OUT_DIR)/synchronization.log

.PHONY: users require-csv

require-csv:
	@if [ ! -f "$(CSV)" ]; then \
		echo "CSV not found: $(CSV)"; \
		echo "Usage: make users [CSV=/path/to/data.csv] [OUT_DIR=/path/to/output]"; \
		exit 2; \
	fi

users: require-csv
	@mkdir -p "$(OUT_DIR)"
	@$(TOOLS)/vpn_values "$(CSV)" > "$(PERSON_CODES_LOG)"
	@cat "$(PERSON_CODES_LOG)"
	@$(TOOLS)/add_users "$(CSV)" > "$(LOCAL_ADD_LOG)" 2>&1 || { cat "$(LOCAL_ADD_LOG)"; exit 1; }
	@grep WARN "$(LOCAL_ADD_LOG)" || true
	@COMPUTE_NODES="$(COMPUTE_NODES)" $(TOOLS)/synchronize_accounts > "$(SYNCHRONIZATION_LOG)" 2>&1 || { cat "$(SYNCHRONIZATION_LOG)"; exit 1; }
	@cat "$(SYNCHRONIZATION_LOG)"
