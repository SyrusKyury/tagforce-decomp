#!/usr/bin/env python3
"""Offline unit checks for shortlist logic; these are not game tests."""
import unittest
from plan_batch import reconcile, held_by_claim

class PlanTests(unittest.TestCase):
    def test_exact_join_and_claim_filter(self):
        def k(address, semantic='structural_association_only'):
            return {'function_id': 'libduel_eng:'+address, 'module':'libduel_eng','semantic_status':semantic,'evidence_links':'1','registry_rows':'2','enumerator_rows':'0'}
        kb=[k('09e6b800'),k('09e6b804'),k('09e6b808'),k('09e6b80c'),k('09e6b810','source_contract_reviewed'),k('09e6b814'),k('09e6b818')]
        fields=['id','size','status','user','pr']
        rows=[[kb[0]['function_id'],4,'done','SyrusKyury',1],[kb[1]['function_id'],4,'done','Other',2],[kb[2]['function_id'],4,'review','SyrusKyury',3],[kb[3]['function_id'],4,'todo','',0],[kb[4]['function_id'],8,'todo','',0],[kb[5]['function_id'],4,'todo','',0]]
        a={'fields':fields,'functions':rows,'updated':'2026-12-15T18:22:45+00:00'}
        s={'active_claims':[{'id':kb[3]['function_id']}],'module_claims':[{'what':'libduel_eng:09e6b814-09e6b820'}]}
        r=reconcile(kb,a,s,limit=50)
        self.assertEqual(r['private_intersection_by_upstream_status'],{'done':2,'review':1,'todo':3,'not_in_upstream_catalog':1})
        self.assertEqual(r['private_intersection_by_credit'],{'done_ours':1,'done_others':1,'review_ours':1})
        self.assertEqual(r['private_not_done_or_review'],4)
        self.assertEqual([x['id'] for x in r['candidates']],[kb[4]['function_id']])
        self.assertTrue(held_by_claim(kb[4]['function_id'],[{'what':'libduel_eng:*'}]))
        self.assertFalse(held_by_claim(kb[4]['function_id'],[{'what':'BOOT:*'}]))

if __name__=='__main__':unittest.main()
