NR == FNR {
    if ($3 ~ /^frame=/) {
        gsub(/(left|center|right)=/, "")
        expected[++count] = $5 " " $6 " " $7
    }
    next
}

/Orbit GPU [0-9]+ / && matched < count {
    sample = $(NF-3)
    pixels = $(NF-2) " " $(NF-1) " " $NF
    # The guest and Vulkan interpolate green with slightly different rounding.
    gsub(/ff30b[cde]ff/, "ff30bdff", pixels)
    if (pixels == expected[matched+1] && (!matched || sample > previous)) {
        previous = sample
        ++matched
        print "GPU sample", sample, pixels
    }
}

END { exit !(count == 5 && matched == count) }
