#!/usr/bin/env bash
set -euo pipefail

out_dir="${1:-certs}"
mkdir -p "$out_dir"

openssl genrsa -out "$out_dir/ca.key" 4096
openssl req -x509 -new -nodes -key "$out_dir/ca.key" -sha256 -days 3650 \
  -out "$out_dir/ca.crt" -subj "/CN=acselerometer-ca"

generate_cert() {
  local name="$1"
  local extended_key_usage="$2"
  local san_block="$3"

  local ext_file="$out_dir/${name}.ext"
  openssl genrsa -out "$out_dir/${name}.key" 2048
  openssl req -new -key "$out_dir/${name}.key" -out "$out_dir/${name}.csr" \
    -subj "/CN=${name}"

  cat > "$ext_file" <<EOF
basicConstraints=CA:FALSE
keyUsage=digitalSignature,keyEncipherment
extendedKeyUsage=${extended_key_usage}
subjectAltName=${san_block}
EOF

  openssl x509 -req -in "$out_dir/${name}.csr" -CA "$out_dir/ca.crt" -CAkey "$out_dir/ca.key" \
    -CAcreateserial -out "$out_dir/${name}.crt" -days 825 -sha256 -extfile "$ext_file"
  rm -f "$out_dir/${name}.csr" "$ext_file"
}

generate_cert server "serverAuth,clientAuth" "DNS:server,DNS:localhost,IP:127.0.0.1"
generate_cert node_a "clientAuth" "DNS:node_a,DNS:localhost,IP:127.0.0.1"
generate_cert node_b "serverAuth,clientAuth" "DNS:node_b,DNS:localhost,IP:127.0.0.1"

echo "Certificates generated in $out_dir"
