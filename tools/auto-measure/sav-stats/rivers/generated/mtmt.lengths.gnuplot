#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.323900"
"5","4.579900"
"6","1.784200"
"7","1.358300"
"8","0.915300"
"9","0.547100"
"10","0.335700"
"11","0.227200"
"12","0.151100"
"13","0.103200"
"14","0.067600"
"15","0.047400"
"16","0.032100"
"17","0.020200"
"18","0.014700"
"19","0.009500"
"20","0.006000"
"21","0.006100"
"22","0.003900"
"23","0.003600"
"24","0.001900"
"25","0.001600"
"26","0.000700"
"27","0.000700"
"28","0.000400"
"29","0.000800"
"30","0.000200"
"31","0.000200"
"32","0.000000"
"33","0.000100"
"34","0.000000"
"35","0.000100"
"36","0.000000"
"37","0.000000"
"38","0.000100"
"39","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mtmt) [10000]"
set key outside right
set grid
set xlabel "Length"
set ylabel "Count Per Map"
set key autotitle columnhead
set xrange [1:20]
set yrange [0:20]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
