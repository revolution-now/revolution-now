#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","mountains","hills","clearing"
"1","0.000000","0.000000","0.000000"
"2","-2.124025","-2.207683","-2.289665"
"3","-3.963427","-4.123928","-3.504275"
"4","-5.701967","-5.813751","-4.279982"
"5","-7.214064","-7.429381","-4.911038"
"6","-9.050275","-9.014278","-5.512894"
"7","-10.937344","-10.564875","-6.150562"
"8","-12.546782","-12.510785","-6.997860"
"9","-12.546782","-12.510785","-7.318167"
"10","-12.546782","-12.510785","-7.895802"
"11","-12.546782","-12.510785","-8.684259"
"12","-12.546782","-12.510785","-9.705910"
"13","-12.546782","-12.510785","-9.705910"
"14","-12.546782","-12.510785","-11.209988"
"15","-12.546782","-12.510785","-11.209988"
"16","-12.546782","-12.510785","-11.209988"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Range Length Histogram (generated) (ttmm) [10000]"
set key outside right
set grid
set xlabel "Length (cardinal adjacent)"
set ylabel "Frequency"
set key autotitle columnhead
set xrange [1:30]
set yrange [-20:0]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
