# Generate src/core/generated/idna2008-ranges.h from Idna2008-17.0.0.txt.

/^#/ { next }
NF < 2 { next }
{
    token = $1
    sub(/;.*/, "", token)
    status = ($2 == ";" ? $3 : $2)
    sub(/;.*/, "", status)
    split(token, range, /\.\./)

    if (status == "PVALID") {
        value = "C_IDNA_PVALID"
    } else if (status == "CONTEXTJ") {
        value = "C_IDNA_CONTEXTJ"
    } else if (status == "CONTEXTO") {
        value = "C_IDNA_CONTEXTO"
    } else if (status == "DISALLOWED") {
        value = "C_IDNA_DISALLOWED"
    } else {
        value = "C_IDNA_UNASSIGNED"
    }
    printf "    {0x%s, 0x%s, %s},\n", range[1], (range[2] == "" ? range[1] : range[2]), value
}
