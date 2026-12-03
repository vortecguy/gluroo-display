set -e
cd /opt/gluroo-wake/piper-sample-generator
G() { PYTHONPATH=. ../venv/bin/python -m piper_sample_generator "$1" --model models/en_US-libritts_r-medium.pt --max-samples $2 --batch-size 64 --max-speakers 700 --length-scales 0.8 0.9 1.0 1.1 1.2 --noise-scales 0.5 0.667 0.8 --output-dir "$3" 2>&1 | tail -1; }
G "hey gloo roo" 7000 /opt/gluroo-wake/samples/pos_a
G "hey glue roo" 2000 /opt/gluroo-wake/samples/pos_b
G "hey, gloo roo" 1000 /opt/gluroo-wake/samples/pos_c
for t in "hey guru" "hey google" "hey kangaroo" "gloo roo" "hey glue" "hey you" "hey there" "hey lou" "a glue room" "hey blue room" "hey true" "hey groovy" "okay gloo" "hey grew"; do
  G "$t" 400 "/opt/gluroo-wake/samples/neg/$(echo $t | tr " " _)"
done
echo GEN-DONE
